CXX = g++

main: main.o clsCrypto.o
	$(CXX) $(LDFLAGS) -o $@ $^ $(LDLIBS)

main.o clsCrypto.o: clsCrypto.h

.PHONY: clean
clean:
	$(RM) main main.o clsCrypto.o
