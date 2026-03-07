all: libcheat.so

libcheat.so: cheat.cpp
	g++ -shared -fPIC -o libcheat.so cheat.cpp -lSDL2 -lGL -ldl

clean:
	rm -f libcheat.so
