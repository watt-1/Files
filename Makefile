CXX = g++

SOURCES := $(wildcard *.cpp Encryptions/common/*.cpp) \
	Encryptions/Encryptions/AES.cpp \
	Encryptions/Encryptions/SymAlg.cpp
OBJECTS := $(SOURCES:.cpp=.o)

main: $(OBJECTS)
	$(CXX) $(LDFLAGS) -o $@ $^ $(LDLIBS)

main.o clsCrypto.o: clsCrypto.h

.PHONY: clean
clean:
	$(RM) main $(OBJECTS)
