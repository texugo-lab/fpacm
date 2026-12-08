fpacm: src/init.cpp
	git submodule update --init
	make -C libluacpp
	$(CXX) $^ -o $@
