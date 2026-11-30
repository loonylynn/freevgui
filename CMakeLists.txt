#
# Copyright (c) 2016 Alibek Omarov
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.
#

cmake_minimum_required(VERSION 3.9)
project(FREEVGUI)

if(WIN32)
	set(FREEVGUI_PLATFORM win32)
else()
	set(FREEVGUI_PLATFORM posix)
endif()

file(GLOB FREEVGUI_SOURCES
	*.cpp
	controls/*.cpp
	platform/common/*.cpp
	platform/${FREEVGUI_PLATFORM}/*.cpp)

if(USE_STATIC_FREEVGUI)
	file(GLOB FREEVGUI_XASH_SOURCES platform/xash3d-fwgs/*.cpp)
	list(APPEND FREEVGUI_SOURCES ${FREEVGUI_XASH_SOURCES})
	set(FREEVGUI_XASH_SUPPORT ON)
endif()

if(USE_STATIC_FREEVGUI)
	add_library(vgui STATIC ${FREEVGUI_SOURCES})
else()
	add_library(vgui SHARED ${FREEVGUI_SOURCES})
endif()

target_include_directories(vgui PRIVATE .)
target_compile_features(vgui PUBLIC cxx_std_11)

# the Win32 font backend rasterises through GDI
if(WIN32)
	target_link_libraries(vgui PRIVATE gdi32)
endif()

# POSIX fonts supplied by a game are rasterised from memory with FreeType.
# Keep the Win32 GDI backend independent of this dependency.
if(NOT WIN32 AND NOT ANDROID)
	find_package(PkgConfig REQUIRED)
	target_compile_definitions(vgui PRIVATE VGUI_HAVE_FREETYPE=1)

	# On Debian/Ubuntu x86_64 hosts, CMake's PkgConfig imported target can
	# resolve -lfreetype to the host's 64-bit library even when the SDK is
	# configured with -m32 and pkg-config is using i386 metadata. In that
	# configuration, use pkg-config only for headers/compiler flags and link
	# directly to the i386 library selected by the parent SDK CMakeLists.txt.
	if(CMAKE_SYSTEM_NAME STREQUAL "Linux"
		AND NOT 64BIT
		AND HLSDK_FORCE_I386_FREETYPE)
		pkg_check_modules(FREETYPE REQUIRED freetype2)
		target_include_directories(vgui PRIVATE ${FREETYPE_INCLUDE_DIRS})
		target_compile_options(vgui PRIVATE ${FREETYPE_CFLAGS_OTHER})
		target_link_libraries(vgui PRIVATE "${HLSDK_FORCE_I386_FREETYPE}")
		message(STATUS "FreeVGUI: linking 32-bit FreeType: ${HLSDK_FORCE_I386_FREETYPE}")
	else()
		pkg_check_modules(FREETYPE REQUIRED IMPORTED_TARGET freetype2)
		target_link_libraries(vgui PRIVATE PkgConfig::FREETYPE)
	endif()
endif()

if(FREEVGUI_XASH_SUPPORT)
	target_include_directories(vgui PRIVATE ../engine)

	# rename the entry point to what the engine looks for in the client library
	if(USE_STATIC_FREEVGUI)
		target_compile_definitions(vgui PRIVATE INTERNAL_VGUI_SUPPORT)
	endif()
endif()

set_target_properties(vgui PROPERTIES
	POSITION_INDEPENDENT_CODE 1
	BUILD_RPATH "$ORIGIN"
	INSTALL_RPATH "$ORIGIN")

# freevgui must match original vgui library name: vgui.so (no lib prefix).
if(NOT WIN32 AND NOT USE_STATIC_FREEVGUI)
	set_target_properties(vgui PROPERTIES PREFIX "")
endif()
