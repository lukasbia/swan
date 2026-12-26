#include "elang/Lexer.hpp"
#include "elang/ir/IR.hpp"
#include "elang/parser/Parser.hpp"
#include "elang/semantic/SemanticAnalyzer.hpp"

#include <cassert>
#include <string>
#include <utility>

struct FrontendResult {
    elang::ast::Program program;
    elang::semantic::AnalysisResult semantic;
};

static FrontendResult buildFrontend(const std::string& source) {
    elang::Lexer lexer(source, "ir-test.bac");
    auto lexed = lexer.tokenize();

    assert(lexed.ok());

    elang::parser::Parser parser(std::move(lexed.tokens));
    auto parsed = parser.parse();

    assert(parsed.ok());

    elang::semantic::SemanticAnalyzer analyzer;
    auto semantic = analyzer.analyze(parsed);

    return {
        std::move(parsed.program),
        std::move(semantic)
    };
}

int main() {
    auto program = buildFrontend(
        "fn add(a int, b int) -> int\n"
        "    let total = a + b\n"
        "    return total\n"
        "let answer = add(20, 22)\n"
        "if true\n"
        "    print(\"ready\")\n"
        "else\n"
        "    print(\"unavailable\")\n"
    );

    assert(program.semantic.ok());

    elang::ir::IRGenerator generator;
    auto generated = generator.generate(program.program, program.semantic);

    assert(generated.ok());
    assert(generated.module.functions.size() == 2);
    assert(generated.module.functions.front().name == "add");
    assert(generated.module.functions.front().symbol != elang::ir::InvalidSymbol);
    assert(generated.module.functions.front().parameters.size() == 2);
    assert(!generated.module.symbols.empty());

    auto loopProgram = buildFrontend(
        "var sum int = 0\n"
        "for i in 1 upto 3\n"
        "    sum = sum + i\n"
        "while sum < 10\n"
        "    sum = sum + 1\n"
        "loop\n"
        "    break\n"
    );

    assert(loopProgram.semantic.ok());

    auto loopIR = generator.generate(loopProgram.program, loopProgram.semantic);

    assert(loopIR.ok());
    assert(loopIR.module.functions.size() == 1);
    assert(loopIR.module.functions.front().blocks.size() >= 8);

    auto arrayAndIteratorProgram = buildFrontend(
        "var total int = 0\n"
        "let values = [1, 2, 3]\n"
        "values[1] = 5\n"
        "for item in values\n"
        "    total = total + item\n"
        "let first = values[0]\n"
        "let count = values.length\n"
    );

    assert(arrayAndIteratorProgram.semantic.ok());
    auto arrayAndIteratorIR = generator.generate(
        arrayAndIteratorProgram.program,
        arrayAndIteratorProgram.semantic
    );
    assert(arrayAndIteratorIR.ok());

    bool sawArrayConstruction = false;
    bool sawIndexedRead = false;
    bool sawIndexedWrite = false;
    bool sawIteratorBegin = false;
    bool sawIteratorHasNext = false;
    bool sawIteratorNext = false;
    for (const auto& function : arrayAndIteratorIR.module.functions) {
        for (const auto& block : function.blocks) {
            for (const auto& instruction : block.instructions) {
                sawArrayConstruction |= instruction.opcode ==
                    elang::ir::Opcode::ArrayConstruct;
                sawIndexedRead |= instruction.opcode ==
                    elang::ir::Opcode::GetIndex;
                sawIndexedWrite |= instruction.opcode ==
                    elang::ir::Opcode::SetIndex;
                sawIteratorBegin |= instruction.opcode ==
                    elang::ir::Opcode::IteratorBegin;
                sawIteratorHasNext |= instruction.opcode ==
                    elang::ir::Opcode::IteratorHasNext;
                sawIteratorNext |= instruction.opcode ==
                    elang::ir::Opcode::IteratorNext;
            }
        }
    }
    assert(sawArrayConstruction);
    assert(sawIndexedRead);
    assert(sawIndexedWrite);
    assert(sawIteratorBegin);
    assert(sawIteratorHasNext);
    assert(sawIteratorNext);

    auto dynamicFunctionProgram = buildFrontend(
        "fn apply(callback Function<int,int>, value int) -> int\n"
        "    return callback(value)\n"
        "fn increment(value int) -> int\n"
        "    return value + 1\n"
        "fn main() -> int\n"
        "    return apply(increment, 41)\n"
    );
    assert(dynamicFunctionProgram.semantic.ok());
    auto dynamicFunctionIR = generator.generate(
        dynamicFunctionProgram.program,
        dynamicFunctionProgram.semantic
    );
    assert(dynamicFunctionIR.ok());
    bool sawDynamicIndirectCall = false;
    for (const auto& function : dynamicFunctionIR.module.functions) {
        if (function.name != "apply") continue;
        for (const auto& block : function.blocks) {
            for (const auto& instruction : block.instructions) {
                sawDynamicIndirectCall |= instruction.opcode ==
                    elang::ir::Opcode::IndirectCall;
            }
        }
    }
    assert(sawDynamicIndirectCall);

    auto asyncAwaitProgram = buildFrontend(
        "async fn compute(value int) -> int\n"
        "    return value + 1\n"
        "async fn caller() -> int\n"
        "    return await compute(41)\n"
    );
    assert(asyncAwaitProgram.semantic.ok());
    auto asyncAwaitIR = generator.generate(
        asyncAwaitProgram.program,
        asyncAwaitProgram.semantic
    );
    assert(asyncAwaitIR.ok());
    bool sawTaskConstruction = false;
    bool sawTaskExtraction = false;
    bool sawAsyncFunctionType = false;
    for (const auto& function : asyncAwaitIR.module.functions) {
        sawAsyncFunctionType |= function.name == "compute" &&
            function.returnType.kind == elang::ir::TypeKind::Task;
        for (const auto& block : function.blocks) {
            for (const auto& instruction : block.instructions) {
                sawTaskConstruction |= instruction.opcode ==
                    elang::ir::Opcode::TaskConstruct;
                sawTaskExtraction |= instruction.opcode ==
                    elang::ir::Opcode::TaskGet;
            }
        }
    }
    assert(sawAsyncFunctionType);
    assert(sawTaskConstruction);
    assert(sawTaskExtraction);

    auto nestedClosureProgram = buildFrontend(
        "fn outer(value int) -> int\n"
        "    var offset int = 5\n"
        "    fn inner() -> int\n"
        "        return value + offset\n"
        "    let callback = inner\n"
        "    return callback()\n"
    );
    assert(nestedClosureProgram.semantic.ok());
    auto nestedClosureIR = generator.generate(
        nestedClosureProgram.program,
        nestedClosureProgram.semantic
    );
    assert(nestedClosureIR.ok());
    bool sawClosureReference = false;
    bool sawClosureIndirectCall = false;
    bool sawCapturedLoad = false;
    bool sawNestedCaptures = false;
    for (const auto& function : nestedClosureIR.module.functions) {
        if (function.name == "inner" || function.name == "outer.inner") {
            sawNestedCaptures = function.captures.size() == 2;
        }
        for (const auto& block : function.blocks) {
            for (const auto& instruction : block.instructions) {
                sawClosureReference |= instruction.opcode ==
                    elang::ir::Opcode::FunctionReference;
                sawClosureIndirectCall |= instruction.opcode ==
                    elang::ir::Opcode::IndirectCall;
                sawCapturedLoad |= instruction.opcode == elang::ir::Opcode::Load &&
                    instruction.symbol != elang::ir::InvalidSymbol;
            }
        }
    }
    assert(sawNestedCaptures);
    assert(sawClosureReference);
    assert(sawClosureIndirectCall);
    assert(sawCapturedLoad);

    auto payloadEnumProgram = buildFrontend(
        "enum Result\n"
        "    Ok(value int)\n"
        "    Failed\n"
        "let success = Result.Ok(42)\n"
        "let failed = Result.Failed\n"
        "match success\n"
        "    case Result.Ok\n"
        "        pass\n"
        "    case Result.Failed\n"
        "        pass\n"
    );
    assert(payloadEnumProgram.semantic.ok());
    auto payloadEnumIR = generator.generate(
        payloadEnumProgram.program,
        payloadEnumProgram.semantic
    );
    assert(payloadEnumIR.ok());
    assert(payloadEnumIR.module.types.size() == 1);
    assert(payloadEnumIR.module.types.front().kind == "enum");
    assert(payloadEnumIR.module.types.front().members.front().payloadNames.size() == 1);
    bool sawPayloadConstruction = false;
    for (const auto& function : payloadEnumIR.module.functions) {
        for (const auto& block : function.blocks) {
            for (const auto& instruction : block.instructions) {
                sawPayloadConstruction |= instruction.opcode ==
                    elang::ir::Opcode::EnumConstruct;
            }
        }
    }
    assert(sawPayloadConstruction);

    auto aggregateProgram = buildFrontend(
        "struct User\n"
        "    id int\n"
        "enum State\n"
        "    Ready\n"
        "type UserId = int\n"
    );

    assert(aggregateProgram.semantic.ok());

    auto aggregateIR = generator.generate(
        aggregateProgram.program,
        aggregateProgram.semantic
    );

    assert(aggregateIR.ok());
    assert(aggregateIR.module.types.size() == 2);
    assert(aggregateIR.module.types.front().members.size() == 1);

    auto enumAndStringProgram = buildFrontend(
        "enum Direction\n"
        "    North\n"
        "    South\n"
        "fn direction() -> Direction\n"
        "    return Direction.South\n"
        "fn greeting() -> string\n"
        "    return \"Swan\" + \"Lang\"\n"
        "let initialDirection = Direction.North\n"
    );

    assert(enumAndStringProgram.semantic.ok());

    auto enumAndStringIR = generator.generate(
        enumAndStringProgram.program,
        enumAndStringProgram.semantic
    );

    assert(enumAndStringIR.ok());

    bool sawEnumVariant = false;
    bool sawStringConcatenation = false;

    for (const auto& function : enumAndStringIR.module.functions) {
        for (const auto& block : function.blocks) {
            for (const auto& instruction : block.instructions) {
                if (instruction.opcode == elang::ir::Opcode::Constant &&
                    instruction.type.kind == elang::ir::TypeKind::Enum &&
                    instruction.text == "1") {
                    sawEnumVariant = true;
                }

                if (instruction.opcode == elang::ir::Opcode::Binary &&
                    instruction.text == "+" &&
                    instruction.type.kind == elang::ir::TypeKind::String) {
                    sawStringConcatenation = true;
                }
            }
        }
    }

    assert(sawEnumVariant);
    assert(sawStringConcatenation);

    auto invalidProgram = buildFrontend(
        "let value = missing\n"
    );

    assert(!invalidProgram.semantic.ok());

    auto rejectedIR = generator.generate(
        invalidProgram.program,
        invalidProgram.semantic
    );

    assert(!rejectedIR.ok());
    assert(rejectedIR.module.functions.empty());

    auto verifierProgram = buildFrontend(
        "let value = 10\n"
    );

    auto verifierIR = generator.generate(
        verifierProgram.program,
        verifierProgram.semantic
    );

    assert(verifierIR.ok());

    elang::ir::Verifier verifier;
    const auto verifierDiagnostics = verifier.verify(verifierIR.module);

    assert(verifierDiagnostics.empty());

    elang::ir::Module malformedModule;
    elang::ir::Function malformedFunction;
    malformedFunction.name = "malformed";
    elang::ir::BasicBlock malformedBlock;
    malformedBlock.id = 1;
    malformedBlock.name = "entry";

    elang::ir::Instruction malformedLoad;
    malformedLoad.opcode = elang::ir::Opcode::Load;
    malformedLoad.result = 1;
    malformedLoad.operands = {999};
    malformedBlock.instructions.push_back(malformedLoad);

    elang::ir::Terminator malformedReturn;
    malformedReturn.kind = elang::ir::Terminator::Kind::Return;
    malformedReturn.value = 999;
    malformedBlock.terminator = malformedReturn;
    malformedFunction.blocks.push_back(malformedBlock);
    malformedModule.functions.push_back(malformedFunction);

    const auto malformedDiagnostics = verifier.verify(malformedModule);
    assert(malformedDiagnostics.size() >= 2);

    elang::ir::Module unterminatedModule;
    elang::ir::Function unterminatedFunction;
    unterminatedFunction.name = "unterminated";
    elang::ir::BasicBlock unterminatedBlock;
    unterminatedBlock.id = 1;
    unterminatedBlock.name = "entry";
    unterminatedFunction.blocks.push_back(unterminatedBlock);
    unterminatedModule.functions.push_back(unterminatedFunction);

    const auto unterminatedDiagnostics = verifier.verify(unterminatedModule);
    assert(!unterminatedDiagnostics.empty());

    elang::ir::Module duplicateSymbolModule;
    elang::ir::Function firstFunction;
    firstFunction.name = "first";
    firstFunction.symbol = 42;
    elang::ir::BasicBlock firstEntry;
    firstEntry.id = 1;
    firstEntry.name = "entry";
    firstEntry.terminator.kind = elang::ir::Terminator::Kind::Return;
    firstFunction.blocks.push_back(firstEntry);

    elang::ir::Function secondFunction;
    secondFunction.name = "second";
    secondFunction.symbol = 42;
    elang::ir::BasicBlock secondEntry;
    secondEntry.id = 1;
    secondEntry.name = "entry";
    secondEntry.terminator.kind = elang::ir::Terminator::Kind::Return;
    secondFunction.blocks.push_back(secondEntry);

    duplicateSymbolModule.functions.push_back(firstFunction);
    duplicateSymbolModule.functions.push_back(secondFunction);

    const auto duplicateSymbolDiagnostics = verifier.verify(duplicateSymbolModule);
    assert(!duplicateSymbolDiagnostics.empty());

    elang::ir::Module useBeforeDefinitionModule;
    elang::ir::Function useBeforeDefinitionFunction;
    useBeforeDefinitionFunction.name = "use_before_definition";
    elang::ir::BasicBlock useBeforeDefinitionBlock;
    useBeforeDefinitionBlock.id = 1;
    useBeforeDefinitionBlock.name = "entry";

    elang::ir::Instruction earlyUse;
    earlyUse.opcode = elang::ir::Opcode::Unary;
    earlyUse.result = 1;
    earlyUse.operands = {2};
    earlyUse.text = "-";
    useBeforeDefinitionBlock.instructions.push_back(earlyUse);

    elang::ir::Instruction lateDefinition;
    lateDefinition.opcode = elang::ir::Opcode::Constant;
    lateDefinition.result = 2;
    lateDefinition.type = {elang::ir::TypeKind::Int, "i64"};
    lateDefinition.text = "1";
    useBeforeDefinitionBlock.instructions.push_back(lateDefinition);

    elang::ir::Terminator useBeforeDefinitionReturn;
    useBeforeDefinitionReturn.kind = elang::ir::Terminator::Kind::Return;
    useBeforeDefinitionBlock.terminator = useBeforeDefinitionReturn;
    useBeforeDefinitionFunction.blocks.push_back(useBeforeDefinitionBlock);
    useBeforeDefinitionModule.functions.push_back(useBeforeDefinitionFunction);

    const auto useBeforeDefinitionDiagnostics =
        verifier.verify(useBeforeDefinitionModule);
    assert(!useBeforeDefinitionDiagnostics.empty());

    elang::ir::Module nonDominatingDefinitionModule;
    elang::ir::Function nonDominatingDefinitionFunction;
    nonDominatingDefinitionFunction.name = "non_dominating_definition";

    elang::ir::BasicBlock dominanceEntry;
    dominanceEntry.id = 1;
    dominanceEntry.name = "entry";

    elang::ir::Instruction branchCondition;
    branchCondition.opcode = elang::ir::Opcode::Constant;
    branchCondition.result = 1;
    branchCondition.type = {elang::ir::TypeKind::Bool, "bool"};
    branchCondition.text = "true";
    dominanceEntry.instructions.push_back(branchCondition);

    elang::ir::Terminator split;
    split.kind = elang::ir::Terminator::Kind::ConditionalBranch;
    split.condition = 1;
    split.first = 2;
    split.second = 3;
    dominanceEntry.terminator = split;

    elang::ir::BasicBlock definingBranch;
    definingBranch.id = 2;
    definingBranch.name = "defining";
    elang::ir::Instruction branchLocalValue;
    branchLocalValue.opcode = elang::ir::Opcode::Constant;
    branchLocalValue.result = 2;
    branchLocalValue.type = {elang::ir::TypeKind::Int, "i64"};
    branchLocalValue.text = "42";
    definingBranch.instructions.push_back(branchLocalValue);
    elang::ir::Terminator definingReturn;
    definingReturn.kind = elang::ir::Terminator::Kind::Return;
    definingBranch.terminator = definingReturn;

    elang::ir::BasicBlock usingBranch;
    usingBranch.id = 3;
    usingBranch.name = "using";
    elang::ir::Instruction invalidCrossBlockUse;
    invalidCrossBlockUse.opcode = elang::ir::Opcode::Unary;
    invalidCrossBlockUse.result = 3;
    invalidCrossBlockUse.operands = {2};
    invalidCrossBlockUse.text = "-";
    usingBranch.instructions.push_back(invalidCrossBlockUse);
    elang::ir::Terminator usingReturn;
    usingReturn.kind = elang::ir::Terminator::Kind::Return;
    usingBranch.terminator = usingReturn;

    nonDominatingDefinitionFunction.blocks.push_back(dominanceEntry);
    nonDominatingDefinitionFunction.blocks.push_back(definingBranch);
    nonDominatingDefinitionFunction.blocks.push_back(usingBranch);
    nonDominatingDefinitionModule.functions.push_back(
        nonDominatingDefinitionFunction
    );

    const auto nonDominatingDiagnostics =
        verifier.verify(nonDominatingDefinitionModule);
    assert(!nonDominatingDiagnostics.empty());

    elang::ir::Module invalidExternalModule;
    elang::ir::Function invalidExternalFunction;
    invalidExternalFunction.name = "external_duplicate_parameters";
    invalidExternalFunction.external = true;

    elang::ir::Parameter firstExternalParameter;
    firstExternalParameter.value = 1;
    firstExternalParameter.symbol = 100;
    firstExternalParameter.name = "first";

    elang::ir::Parameter secondExternalParameter;
    secondExternalParameter.value = 1;
    secondExternalParameter.symbol = 101;
    secondExternalParameter.name = "second";

    invalidExternalFunction.parameters.push_back(firstExternalParameter);
    invalidExternalFunction.parameters.push_back(secondExternalParameter);
    invalidExternalModule.functions.push_back(invalidExternalFunction);

    const auto invalidExternalDiagnostics =
        verifier.verify(invalidExternalModule);
    assert(!invalidExternalDiagnostics.empty());

    elang::ir::Module invalidInstructionModule;
    elang::ir::Function invalidInstructionFunction;
    invalidInstructionFunction.name = "invalid_instruction_result";

    elang::ir::BasicBlock invalidInstructionEntry;
    invalidInstructionEntry.id = 1;
    invalidInstructionEntry.name = "entry";

    elang::ir::Instruction invalidStore;
    invalidStore.opcode = elang::ir::Opcode::Store;
    invalidStore.result = 1;
    invalidStore.operands = {2, 3};
    invalidStore.type = {elang::ir::TypeKind::Void, "void"};
    invalidInstructionEntry.instructions.push_back(invalidStore);

    elang::ir::Terminator invalidInstructionReturn;
    invalidInstructionReturn.kind = elang::ir::Terminator::Kind::Return;
    invalidInstructionEntry.terminator = invalidInstructionReturn;
    invalidInstructionFunction.blocks.push_back(invalidInstructionEntry);
    invalidInstructionModule.functions.push_back(invalidInstructionFunction);

    const auto invalidInstructionDiagnostics =
        verifier.verify(invalidInstructionModule);
    assert(!invalidInstructionDiagnostics.empty());

    elang::ir::Module malformedTerminatorModule;
    elang::ir::Function malformedTerminatorFunction;
    malformedTerminatorFunction.name = "malformed_terminator";

    elang::ir::BasicBlock malformedTerminatorEntry;
    malformedTerminatorEntry.id = 1;
    malformedTerminatorEntry.name = "entry";

    elang::ir::Terminator malformedBranch;
    malformedBranch.kind = elang::ir::Terminator::Kind::Branch;
    malformedBranch.first = 2;
    malformedBranch.second = 3;
    malformedTerminatorEntry.terminator = malformedBranch;

    elang::ir::BasicBlock malformedTerminatorTarget;
    malformedTerminatorTarget.id = 2;
    malformedTerminatorTarget.name = "target";
    malformedTerminatorTarget.terminator.kind =
        elang::ir::Terminator::Kind::Return;

    malformedTerminatorFunction.blocks.push_back(malformedTerminatorEntry);
    malformedTerminatorFunction.blocks.push_back(malformedTerminatorTarget);
    malformedTerminatorModule.functions.push_back(malformedTerminatorFunction);

    const auto malformedTerminatorDiagnostics =
        verifier.verify(malformedTerminatorModule);
    assert(!malformedTerminatorDiagnostics.empty());

    auto compoundAssignmentProgram = buildFrontend(
        "fn main() -> int\n"
        "    var count int = 0\n"
        "    count += 1\n"
        "    count -= 2\n"
        "    return count\n"
    );
    assert(compoundAssignmentProgram.semantic.ok());
    auto compoundAssignmentIR = generator.generate(
        compoundAssignmentProgram.program,
        compoundAssignmentProgram.semantic
    );
    assert(compoundAssignmentIR.ok());
    bool sawCompoundAdd = false;
    bool sawCompoundSubtract = false;
    for (const auto& function : compoundAssignmentIR.module.functions) {
        for (const auto& block : function.blocks) {
            for (const auto& instruction : block.instructions) {
                if (instruction.opcode != elang::ir::Opcode::Binary) continue;
                sawCompoundAdd |= instruction.text == "+";
                sawCompoundSubtract |= instruction.text == "-";
            }
        }
    }
    assert(sawCompoundAdd);
    assert(sawCompoundSubtract);

    return 0;
}
