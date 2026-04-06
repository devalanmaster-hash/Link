CXX      ?= g++
CXXFLAGS ?= -Wall -Wextra -O2 -std=c++20

TARGET    = maze_bench
SRCS      = main.cpp linkedlist.cpp
SEED     ?= 0

CPPFLAGS :=
ifneq ($(SEED),0)
CPPFLAGS += -DMAZE_SEED=$(SEED)
endif

.PHONY: all clean nocache nofastpath sweep

all:
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(SRCS) -o $(TARGET)

nocache:
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -DNODECACHE_DISABLE_POSITIONAL_CACHE $(SRCS) -o $(TARGET)_nocache

nofastpath:
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -DNODECACHE_DISABLE_FASTPATH $(SRCS) -o $(TARGET)_nofastpath

sweep:
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -DSWEEP $(SRCS) -o $(TARGET)_sweep

clean:
	rm -f $(TARGET) $(TARGET)_nocache $(TARGET)_nofastpath $(TARGET)_sweep
