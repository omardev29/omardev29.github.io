CXX ?= c++
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
ZLIB = adler32 crc32 deflate trees zutil
OBJECTS = $(addprefix .web/obj/,$(addsuffix .o,$(ZLIB)))
web: tools/web/main.cpp $(wildcard tools/web/*.hpp) $(OBJECTS)
	$(CXX) $(CXXFLAGS) -std=c++23 -Ivendor/json -Ivendor/sha -Ivendor/zlib $< $(OBJECTS) -o $@
.web/obj/%.o: vendor/zlib/%.c $(wildcard vendor/zlib/*.h)
	@mkdir -p .web/obj
	$(CC) -O2 -DZ_SOLO -Ivendor/zlib -c $< -o $@
