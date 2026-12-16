cmake_minimum_required(VERSION 3.21)

project(x264_launcher LANGUAGES CXX)

if(NOT WIN32)
	message(FATAL_ERROR "Simple x264/x265 Launcher can be built for Windows only!")
endif()
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
	message(FATAL_ERROR "Simple x264/x265 Launcher requires a 64-Bit (x64) toolchain!")
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets)
qt_standard_project_setup()

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# ---------------------------------------------------------------------------
# MUtilities (bundled)
# ---------------------------------------------------------------------------

file(GLOB MUTILS_SOURCES CONFIGURE_DEPENDS
	mutils/include/MUtils/*.h
	mutils/src/*.h
	mutils/src/*.cpp
	mutils/src/3rd_party/adler32/include/*.h
	mutils/src/3rd_party/adler32/src/*.cpp
)

add_library(mutils STATIC ${MUTILS_SOURCES})
target_include_directories(mutils PUBLIC mutils/include)
target_compile_definitions(mutils PUBLIC MUTILS_STATIC_LIB)
target_link_libraries(mutils
	PUBLIC  Qt6::Core Qt6::Gui Qt6::Widgets
	PRIVATE winmm psapi sensapi powrprof shlwapi version advapi32 shell32 ole32 user32
)
if(NOT MSVC)
	set_source_files_properties(mutils/src/CPUFeatures_Win32.cpp PROPERTIES COMPILE_OPTIONS "-mxsave")
endif()

# ---------------------------------------------------------------------------
# Simple x264/x265 Launcher
# ---------------------------------------------------------------------------

file(GLOB LAUNCHER_SOURCES CONFIGURE_DEPENDS src/*.h src/*.cpp gui/*.ui)

qt_add_executable(x264_launcher WIN32
	${LAUNCHER_SOURCES}
	res/resources.qrc
	etc/style/qdarkstyle/style.qrc
)

set_target_properties(x264_launcher PROPERTIES AUTOUIC_SEARCH_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/gui")
target_include_directories(x264_launcher PRIVATE src)
target_link_libraries(x264_launcher PRIVATE mutils Qt6::Core Qt6::Gui Qt6::Widgets)

if(MSVC)
	target_sources(x264_launcher PRIVATE x264_launcher.rc etc/manifest/compat.manifest)
endif()

# Copy the encoder binaries next to the program, so that it can be run from the build directory
add_custom_command(TARGET x264_launcher POST_BUILD
	COMMAND "${CMAKE_COMMAND}" -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/res/toolset" "$<TARGET_FILE_DIR:x264_launcher>/toolset"
	VERBATIM
)

# ---------------------------------------------------------------------------
# Installation
# ---------------------------------------------------------------------------

install(TARGETS x264_launcher RUNTIME DESTINATION .)
install(DIRECTORY res/toolset DESTINATION . PATTERN "*.1st" EXCLUDE)
install(FILES Copying.txt HISTORY.txt LICENSE.html LICENSE-Qt.txt README.md DESTINATION .)

# Copy the Visual C++ runtime libraries
if(MSVC)
	set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION ".")
	include(InstallRequiredSystemLibraries)
endif()

# Copy the required Qt libraries and plugins
if(NOT CMAKE_CROSSCOMPILING)
	qt_generate_deploy_app_script(
		TARGET x264_launcher
		OUTPUT_SCRIPT DEPLOY_SCRIPT
		NO_TRANSLATIONS
		NO_COMPILER_RUNTIME
		NO_UNSUPPORTED_PLATFORM_ERROR
	)
	install(CODE "set(QT_DEPLOY_BIN_DIR \".\")\nset(QT_DEPLOY_PLUGINS_DIR \".\")")
	install(SCRIPT ${DEPLOY_SCRIPT})
endif()
