cmake_minimum_required(VERSION 3.16)

project(VirtualPlatform LANGUAGES CXX)

add_compile_definitions(SC_INCLUDE_FX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SystemCLanguage CONFIG REQUIRED)
find_package(OpenCV REQUIRED)

add_executable(VirtualPlatform
	ddr.cpp
	bram.cpp
	transmission_accelerator.cpp
   	transmission_ops.cpp
	dma.cpp
	interconnect.cpp
	cpu.cpp
	vp.cpp
	testbench_vp.cpp

	../spec/hazeremoval.cpp
	../spec/guidedfilter.cpp
)

target_include_directories(VirtualPlatform PRIVATE
	${OpenCV_INCLUDE_DIRS}
	${CMAKE_CURRENT_SOURCE_DIR}/../spec
)

target_link_libraries(VirtualPlatform PRIVATE
	SystemC::systemc
	${OpenCV_LIBS}
)

