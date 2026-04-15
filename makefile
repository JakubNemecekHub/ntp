.DEFAILT_GOAL := all

CXX = g++
CXXFLAGS_RELEASE = -std=c++23 -O2 -DNDEBUG -s -Wall
CXXFLAGS_DEBUG = -std=c++23 -O0 -g -Wall
CXXLIBS = -l sock

SRC = ./src/main.cpp ./src/datagram.h
TARGET = ./build/main

MODE ?= debug

ifeq ($(MODE), release)
	CXXFLAGS = $(CXXFLAGS_RELEASE)
else
	CXXFLAGS = $(CXXFLAGS_DEBUG)
endif

all: $(TARGET)

$(TARGET): $(SRC)
	mkdir -p ./build
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET) $(CXXLIBS)

clear:
	rm -f $(TARGET)
