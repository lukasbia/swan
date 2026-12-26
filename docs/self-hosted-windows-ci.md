# Self-hosted Windows CI runner

The `ci.yml` and `sil-optimizer.yml` workflows target a GitHub Actions runner with the labels `self-hosted` and `windows`. The runner must be Windows x64 and have these tools installed and available on the runner service account's `PATH`:

- CMake 3.16 or newer
- Ninja
- Clang and Clang++ (including the compiler-rt/libFuzzer runtimes used by the fuzz targets)
- LLVM development files, including `LLVMConfig.cmake` and either `llvm-config` or an `LLVM_DIR` environment variable
- Python 3
- Visual Studio Build Tools or an equivalent Windows linker/SDK toolchain supported by the installed Clang distribution

The workflows do not install dependencies: they use the preinstalled Windows toolchain. The CI workflow checks the core commands and exports `LLVM_DIR` from `llvm-config --cmakedir` when available. If LLVM does not provide `llvm-config`, configure `LLVM_DIR` in the runner's environment to the directory containing `LLVMConfig.cmake`.

Register the runner with both default labels, `self-hosted` and `windows`, and ensure its service account can write to the repository workspace and execute the installed toolchain.
