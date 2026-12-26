#pragma once
#include "elang/pipeline/Stage.hpp"
#include "elang/frontend/SourceManager.hpp"
#include "elang/frontend/ModuleResolver.hpp"
#include "elang/ir/IR.hpp"
#include "elang/hir/HIR.hpp"
#include "elang/thir/THIR.hpp"
#include "elang/sil/SIL.hpp"
#include "elang/mir/MIR.hpp"
#include "elang/cmm/CMM.hpp"
#include "elang/linker/Linker.hpp"

namespace elang::monomorphization {
class Collector { public: static pipeline::StageResult run(const ir::Module& module); };
class Specializer { public: static pipeline::StageResult run(ir::Module& module); };
}
namespace elang::llvm_backend {
struct LLVMModuleResult;
struct LLVMObjectResult;
class Generator {
public:
    static pipeline::StageResult run();
    static pipeline::StageResult run(const ir::Module& source, LLVMModuleResult& output);
};
class Verifier {
public:
    static pipeline::StageResult run();
    static pipeline::StageResult run(const LLVMModuleResult& module);
};
class Optimizer {
public:
    static pipeline::StageResult run();
    static pipeline::StageResult run(LLVMModuleResult& module, unsigned optimizationLevel = 2);
};
class TargetCodeGenerator {
public:
    static pipeline::StageResult run();
    static pipeline::StageResult run(
        LLVMModuleResult& module,
        LLVMObjectResult& output,
        const std::string& targetTriple = {},
        const std::string& cpu = "generic"
    );
};
}
namespace elang::emitter {
class Emitter {
public:
    static pipeline::StageResult run();
    static pipeline::StageResult run(const llvm_backend::LLVMObjectResult& object,
                                     const std::string& outputPath);
    static pipeline::StageResult run(const llvm_backend::LLVMModuleResult& module,
                                     const std::string& outputPath);
};
}
