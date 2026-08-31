#include <cstdio> // printf
#include <vector>
#include <string>

void func1() {
	printf("%s\n", __FUNCTION__);
}

namespace my_ns {

	void func2() {
		printf("%s\n", __FUNCTION__);
	}

}

namespace func {
	
	/// <summary>
	/// Korkeamman asteen generaattori funktio, 
	/// joka generoi N:n verran elementtejä vektoriin.
	/// </summary>
	/// <param name="N">Elementtien lukumäärä</param>
	/// <param name="f">Generointifunktio: f(size_t i) -> T </param>
	/// <returns></returns>
	template<typename T>
	auto gen(size_t N, auto f) {
		std::vector<T> res;
		for (size_t i = 0; i < N; ++i) {
			res.push_back(f(i));
		}
		return res;
	}

	/// <summary>
	/// Funktionaalinen Map-funktio: f(T[]) -> T[]
	/// </summary>
	/// <typeparam name="T"></typeparam>
	/// <param name="vec"></param>
	/// <param name="f"></param>
	/// <returns></returns>
	template<typename T>
	auto map(const auto& vec, auto f) {
		return gen<T>(vec.size(), [f,&vec](auto i) {
			return f(vec[i]);
		});
	}

	/// <summary>
	/// Funktionaalinen reduce: f(T[]) -> T
	/// </summary>
	template<typename T>
	auto reduce(const auto& vec, auto f, T initialValue = 0) {
		for (size_t i = 0; i < vec.size(); ++i) {
			initialValue = f(initialValue, vec[i]);
		}
		return initialValue;
	}

	/// <summary>
	/// Funktionaalinen filter-funktio: f(T[]) -> T[]
	/// </summary>
	/// <typeparam name="T"></typeparam>
	/// <param name="vec"></param>
	/// <param name="f">Predikaattifunktio: f(T) -> bool</param>
	/// <returns></returns>
	template<typename T>
	auto filter(const auto& vec, auto f) {
		std::vector<T> res;
		for (size_t i = 0; i < vec.size(); ++i) {
			if (f(vec[i])) {
				res.push_back(vec[i]);
			}
		}
		return res;
	}


	/// Reduce esimerkki: "Sum reduce". Laskee vektorin elementtien summan.
	template<typename T>
	auto sumReduce(const auto& vec) {
		return reduce<T>(vec, [](auto lhs, auto rhs) {
			return lhs + rhs;
		}, 0);
	}

	// Yhden parametrin tulostusfunktio:
	template<typename T>
	void print(const T& val) {
		printf("%s ", std::to_string(val).c_str());
	}

	// Ylikuormitettu yhden parametrin tulostusfunktio std::string tietotyypille:
	template<>
	void print(const std::string& val) {
		printf("%s ", val.c_str());
	}

	// Funktio, joka tulostaa n kappaletta arvoja
	template<typename T, typename ... Args>
	void print(T value, Args ... args) {
		print(value);
		print(std::forward<Args>(args) ...);
	}

	// Funktio, joka tulostaa vektorillisen arvoja
	template<typename T>
	void print(const std::vector<T>& values) {
		for (size_t i = 0; i < values.size(); ++i) {
			print(values[i]);
		}
	}


}


int main() {
	// Variadric arguments esimerkki:
	func::print( 1, 2, 3, 4, 5 );


	func::print(1, 2, 3, 4, 5);


	func1();
	my_ns::func2();

	[]() {
		printf("Hello from lambda: %s\n", __FUNCTION__);
		}();

	const auto myFunc = []() {
		printf("Hello from myFunc: %s\n", __FUNCTION__);
		
	};
	myFunc();

	// Generoi vektorillinen nuymeroita 0-9 väliltä ja korota ne toiseen potenssiin:
	auto values = func::gen<float>(10, [](auto i) {
		return float(i) * float(i); // palauta i^2;
	});

	// tai aloittelijaystävällisempi syntaksi:
	auto pow2 = [](auto num) -> float {
		return float(num * num);
	};

	auto values_new = func::gen<float>(10, pow2);


	func::print(values);
	func::print(values_new);

	const auto zeroes = func::gen<float>(5, [](auto) { return 0.0f; });
	auto twos = func::map<float>(zeroes, [](float valueIn) {
		return float(valueIn + 2);
	});
	printf("\nZeroes:\n");
	func::print(zeroes);
	printf("\nTwos:\n");
	func::print(twos);

	// Laske 1+2+3+4+5
	auto test_values = func::gen<float>(5, [](auto i) {
		return float(i + 1);
	});

	printf("Values: ");
	func::print(test_values);
	auto sumOfValues = func::sumReduce<float>(test_values);
	printf("Sum of values: ");
	func::print(sumOfValues);

	auto test_values2 = func::gen<float>(15, [](auto i) {
		return float(i + 1);
	});
	// Filteröi liian suuret ja liian pienet numerot pois.
	auto filtered = func::filter<float>(test_values2, [](auto value) {
		return value >= 5 && value <= 10;
	});
	printf("Non filtered: ");
	func::print(test_values2);
	printf("Filtered: ");
	func::print(filtered);


	return 0;
}
