# Build the ParkSense HTTP bridge.  Run from the repo root:  make -C server
# Needs a C++11 compiler and server/httplib.h (single header, MIT license):
#   https://github.com/yhirose/cpp-httplib  ->  copy httplib.h into server/
# Header names in ParkingLot.h must match real filenames (case matters on Linux).
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wno-sign-compare
INC      := -I.. -I../data_structures -I../models -I../managers
SRC      := server.cpp ../data_structures/ParkingBST.cpp
LIBS     := -pthread
ifeq ($(OS),Windows_NT)
  LIBS := -lws2_32 -lwsock32
  EXE  := .exe
endif

parksense$(EXE): $(SRC) httplib.h
	$(CXX) $(CXXFLAGS) $(INC) $(SRC) -o $@ $(LIBS)

clean:
	rm -f parksense parksense.exe
