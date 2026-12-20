cmake_minimum_required(VERSION 3.10)
project(Stobx)

set(CMAKE_CXX_STANDARD 17)

find_package(LLVM REQUIRED CONFIG)

include_directories(
    ${LLVM_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/auto_correction
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ownership
)
separate_arguments(LLVM_DEFINITIONS_LIST NATIVE_COMMAND ${LLVM_DEFINITIONS})
add_definitions(${LLVM_DEFINITIONS_LIST})

add_executable(stobx_llvm
    src/main.cpp
    src/Lexer.cpp
    src/Parser.cpp
    src/CodeGen.cpp
    src/SP.cpp
    src/LexerDiag.cpp
    src/ParserDiag.cpp
    src/CodeGenDiag.cpp
    src/SemanticAnalyzer.cpp
    src/auto_correction/DiagnosticUI.cpp
    src/auto_correction/DiagnosticEngine.cpp
    src/auto_correction/CorrectionEngine.cpp
    src/auto_correction/DiagnosticCatalog.cpp
    src/ownership/OwnershipTypes.cpp
    src/ownership/OwnershipDiagnostics.cpp
    src/ownership/MoveTracker.cpp
    src/ownership/OwnershipChecker.cpp
 src/ownership/OwnershipSynthesizer.cpp
    src/ownership/BorrowChecker.cpp
    src/ownership/DropElaborator.cpp
)

llvm_map_components_to_libnames(llvm_libs
    core
    support
    passes
    ${LLVM_TARGETS_TO_BUILD}
)

target_link_libraries(stobx_llvm
    ${llvm_libs}
)

