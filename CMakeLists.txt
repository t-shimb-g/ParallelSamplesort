cmake_minimum_required(VERSION 3.25)
project(SampleSortProj C)

set(CMAKE_C_STANDARD 11)

add_executable(SampleSortProj main.c samplesort.c random.c)
