#include <vector>
#include <stdio.h>

// generate, map, filter, fold:

// generate
template<typename T>
auto generate(auto n, auto f) {
	std::vector<T> res;
	for (int i = 0; i < n; ++i) {
		res.push_back(f(i));
	}
	return res;
}



// map
template<typename T>
auto map(const auto& container, auto f) {
	std::vector<T> res;
	for (size_t i = 0; i < container.size(); ++i) {
		res.push_back(f(i, container[i]));
	}
	return res;
}

template<typename T>
auto map2(const auto& container, auto f) {
	return generate<T>(container.size(), [&](auto i) {
		return f(container[i]);
	});
}

void printVec(const auto& container) {
	map<float>(container, [](auto i, auto value) {
		printf("%d: %f\n", int(i), value);
		return 0;
	});
}

// filter:
template<typename T>
auto filter(const auto& container, auto pred) {
	std::vector<T> res;
	for (size_t i = 0; i < container.size(); ++i) {
		if (pred(i, container[i])) {
			res.push_back(container[i]);
		}
	}
	return res;
}

// fold: f( T[] ) -> T
template<typename T>
T fold(const auto& container, auto f) {
	T res = container[0];
	for (size_t i = 1; i < container.size(); ++i) {
		res = f(res, container[i]);
	}
	return res;
}


int main() {
#if 0
	auto v = generate<float>(10, [](auto i) {
		return float(i);
	});

	auto v1 = generate<float>(10, [](auto i) {
		return 10.0f * float(rand()) / float(RAND_MAX);
	});
#endif

	auto temp = generate<float>(10, [](auto i) {
		return 0.0f;
	});

	auto tempNew = map<float>(temp, [](auto i, auto v) {
		return i;
	});


	// Kasvata tempNew arvoja yhdellä
	auto tempNew2 = map2<float>(tempNew, [](auto value) {
		return value + 1;
	});
	printVec(temp);
	printf("\n");
	printVec(tempNew);
	printf("\n");
	printVec(tempNew2);


	printf("Filter all values below 5:\n");
	printVec(filter<float>(tempNew2, [](auto i, auto value) {
		return value < 5;
	}));

	// Laske kaikki tempNew2 vektorin elementit yhteen:
	float val = fold<float>(tempNew2, [](auto v1, auto v2) {
		return v1 + v2;
	});
	printf("Vec2 sum: %f\n", val);

	return 0;
}