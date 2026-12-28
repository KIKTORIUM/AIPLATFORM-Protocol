CXX ?= c++
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
SODIUM ?= -l:libsodium.so.23
EVIDENCE ?= ../vectors
HEADERS = bytes.hpp bitcoin.hpp registry.hpp

reader: reader.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -std=c++17 $< $(SODIUM) -o $@

unit: unit.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -std=c++17 $< $(SODIUM) -o $@

.PHONY: check clean
check: reader unit
	./unit "$(EVIDENCE)/final.hex"
	node verify.mjs "$(EVIDENCE)"

clean:
	rm -f reader unit

.PHONY: lookup replay
lookup: reader
	@sh replay.sh "$(EVIDENCE)" final

replay: reader
	@sh replay.sh "$(EVIDENCE)"
