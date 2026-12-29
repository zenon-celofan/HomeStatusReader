CXX      ?= g++
CXXFLAGS ?= -std=c++11 -Wall -Wextra -Werror -I ../include -I mocks

SRC      := ../src
MOCKS    := mocks
JSON_INC := /home/n/Arduino/libraries/ArduinoJson/src
TESTS    := test_harness

.PHONY: all clean test

all: $(TESTS)

test_harness: test_harness.cpp $(MOCKS)/EEPROM.cpp $(MOCKS)/Serial.cpp $(MOCKS)/ESP8266WiFi.cpp $(MOCKS)/ESP8266HTTPClient.cpp
	$(CXX) $(CXXFLAGS) -o $@ $^

test: $(TESTS)
	@passed=0; failed=0; \
	for t in $(TESTS); do \
		echo ""; \
		echo "Running $$t..."; \
		./$$t && passed=$$((passed+1)) || failed=$$((failed+1)); \
	done; \
	echo ""; \
	echo "=== Results: $$passed passed, $$failed failed ==="; \
	[ $$failed -eq 0 ]

clean:
	rm -f $(TESTS)
