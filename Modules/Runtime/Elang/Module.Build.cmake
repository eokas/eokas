
set(EOKAS_TARGET_NAME "Elang")
set(EOKAS_TARGET_DIR "${EOKAS_RUNTIME_DIR}/${EOKAS_TARGET_NAME}")

message("EOKAS_TARGET_NAME = ${EOKAS_TARGET_NAME}")
message("EOKAS_TARGET_DIR = ${EOKAS_TARGET_DIR}")


set(EOKAS_HEADER_DIRS
        "${EOKAS_RUNTIME_DIR}"
)

set(EOKAS_LIBRARY_DIRS
)

set(EOKAS_LIBRARY_FILES
        Base
)

file(GLOB EOKAS_SOURCE_FILES
        "${EOKAS_TARGET_DIR}/src/app/App.cpp"
        "${EOKAS_TARGET_DIR}/src/app/Parser.cpp"
        "${EOKAS_TARGET_DIR}/src/app/Scanner.cpp"
        "${EOKAS_TARGET_DIR}/src/sema/*.cpp"
        "${EOKAS_TARGET_DIR}/src/cpp/CppBackend.cpp"
        "${EOKAS_TARGET_DIR}/src/pkg/*.cpp"
)

message("EOKAS_HEADER_DIRS = ${EOKAS_HEADER_DIRS}")
message("EOKAS_LIBRARY_DIRS = ${EOKAS_LIBRARY_DIRS}")
message("EOKAS_HEADER_FILES = ${EOKAS_HEADER_FILES}")
message("EOKAS_SOURCE_FILES = ${EOKAS_SOURCE_FILES}")
message("EOKAS_LIBRARY_FILES = ${EOKAS_LIBRARY_FILES}")


add_executable(${EOKAS_TARGET_NAME} ${EOKAS_HEADER_FILES} ${EOKAS_SOURCE_FILES})
target_include_directories(${EOKAS_TARGET_NAME} PRIVATE ${EOKAS_HEADER_DIRS})
target_link_directories(${EOKAS_TARGET_NAME} PRIVATE ${EOKAS_LIBRARY_DIRS})
target_link_libraries(${EOKAS_TARGET_NAME} ${EOKAS_LIBRARY_FILES})
