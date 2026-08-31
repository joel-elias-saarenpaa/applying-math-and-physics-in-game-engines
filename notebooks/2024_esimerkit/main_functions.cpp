#include <stdio.h>
#include <typeinfo>
#include <functional>

void func1() {
	printf("Called: %s\n", __FUNCTION__);
}

void func2() {
	printf("Called: %s\n", __FUNCTION__);
}

template<typename T>
void printType(T varible) {
	printf("Type: %s\n", typeid(T).name());
}

float sub(float a, float b) {
	return a - b;
}

float add(float a, float b) {
	return sub(a, sub(0, b));
}

void print(float value) {
	printf("%f ", value);
}

template<typename T, typename... Args>
void printVec(T value, Args ...args) {
	print(value);
	print(std::forward<Args>(args)...);
}

int main() {
#if 1
	func1();
	func2();

	// Lambda:
	[]() {
	};

	// Kutsu lamdaa:
	[]() {
		printf("Called lambda: %s\n", __FUNCTION__);
	}   ()  ;

	// M‰‰rit‰ lambda ja sijoita se muutujaan:
	auto myLambda = []() {
		printf("Called lambda: %s\n", __FUNCTION__);
	};
	myLambda();

	// Sijoita eri muuttujaan ja kutsu uudelleen
	auto lambda2 = myLambda;
	lambda2();

	printf("Funktion 1 Tietotyyppi: ");
	printType(func1);
	printf("Funktion 2 Tietotyyppi: ");
	printType(func2);

	void(*myTempFunc)(void) = func1;
	printf("Funktion myTempFunc Tietotyyppi: ");
	printType(myTempFunc);

	printf("Funktion myLambda Tietotyyppi: ");
	printType(myLambda);

	myTempFunc = func1;
	myTempFunc = myLambda;



	// #include <functional>
	std::function< void() > stdFunktio;

	stdFunktio = func1;
	stdFunktio = func2;
	stdFunktio = myLambda;

	// T‰m‰ ei toimi. Ei voida sijoittaa ei puhdasta funktiota normi funktiopointteriin:
	// myTempFunc = [foo]() {};

	// Paratetrin v‰litt‰minen labdalle capture listan kautta:
	int foo = 1;
	stdFunktio = [foo]() {
		printf("foo: %d\n", foo);
		//++foo;
	};

	stdFunktio();
	stdFunktio();
	stdFunktio();
	stdFunktio();


	stdFunktio = [&foo]() {
		++foo;
		printf("foo: %d\n", foo);
	};

	stdFunktio();
	stdFunktio();
	stdFunktio();
	stdFunktio();
#endif

	// Miinuslasku
	//printf("10 - 3 = %f\n", sub(10,3));
	// printf("10 + 3 = %f\n", add(10, 3));
	printf("1 + 1 = %f\n", add(1, 1));

	//std::vector<float> values = { 1.0f, 3.0f, 10.0f };
	//printVec(1.0f, 2.0f, 5.0f);
	return 0;
}