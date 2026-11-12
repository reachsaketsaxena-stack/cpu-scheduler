# Build with:  make        (override compiler with e.g. make CXX=clang++)
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2
TARGET    = scheduler
SRCS      = main.cpp scheduler.cpp report.cpp fifo_queue.cpp circular_queue.cpp min_heap.cpp
OBJS      = $(SRCS:.cpp=.o)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Run every test file through all four algorithms (quantum 3)
test: $(TARGET)
	@for f in tests/*.txt; do echo "##### $$f"; ./$(TARGET) $$f all 3; done

clean:
	rm -f $(OBJS) $(TARGET) $(TARGET).exe

.PHONY: test clean
