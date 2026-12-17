cmake_minimum_required(VERSION 3.16)

project(VirtualPlatform LANGUAGES CXX)

add_compile_definitions(SC_INCLUDE_FX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SystemCLanguage CONFIG REQUIRED)

add_executable(VirtualPlatform
	ddr.cpp
	bram.cpp
	transmission_accelerator.cpp
   	transmission_ops.cpp
	dma.cpp
	interconnect.cpp
	testbench_vp.cpp
)

target_link_libraries(VirtualPlatform PRIVATE
	SystemC::systemc
)

