# make <TYPE> -j$(nproc)
CXX = g++
CXXFLAGS = -Wall -lcurl -lssl -lcrypto -lboost_system -lpthread
CXXFLAGSFINAL = -Wall -O3 -lcurl -lssl -lcrypto -lboost_system -lpthread

main.run: src/QTrade.cpp
	@make clean
	$(CXX) src/QTrade.cpp -o build/QTrade.run $(CXXFLAGS)

final:
	@echo "==> Old compilation files are deleting"
	@make clean
	@echo "==> Compilation process is starting"
	$(CXX) src/QTrade.cpp -o build/QTrade.run $(CXXFLAGSFINAL)
	@echo "==> Compilation process is finished"
	@echo "==> Old compilation files are deleting"
	@rm -f *.o

clean:
	rm -f src/*.o build/QTrade.run
	rm -f ./build/data/tradingBot.log
