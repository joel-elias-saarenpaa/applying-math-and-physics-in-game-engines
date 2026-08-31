#include <stdio.h>
#include <mikroplot/window.h>
#include <glm/glm.hpp>
#include <complex>
#include <glm/gtc/matrix_transform.hpp> // glm::rotate, glm::translate

glm::vec2 rotatePoint(float angle, const glm::vec2& point) {
	auto matRot = glm::rotate(glm::mat4(1.0), angle, glm::vec3(0,0,1));
	auto pointRotated = matRot * glm::vec4(point.x, point.y, 0.0f, 1.0f);
	return glm::vec2(pointRotated.x, pointRotated.y);
}

struct Box {
	glm::vec2 position = glm::vec2(0.0f, 0.0f);
	glm::vec2 halfSize = glm::vec2(0.5f,0.5f);
	glm::vec2 velocity = glm::vec2(0.0f, 0.0f);
	float angle = 0.0f;
	float mass = 1.0f;
	Box* parent = nullptr;

	glm::mat4 getModelMatrix() const {
		auto matRot = glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0, 0, 1));
		auto matTrans = glm::translate(glm::mat4(1), glm::vec3(position.x, position.y, 0.0f));
		auto matModel = matTrans * matRot;
		return matModel;
	}

	glm::mat4 getWorldTansform() const {
		if (parent) {
			// jos on parent, niin koko muunnos on tämän muunnos yhdistettynä parentin muunnokseen:
			return parent->getWorldTansform() * getModelMatrix();
		}
		// Jos ei parenttia, niin palauta pelkkä tämän objektin model matriisi.
		return getModelMatrix();
	}

	auto getVertices() const {

		std::vector<glm::vec2> points;

		// Laitetaan ensin ns object spacessa olevat verteksit pointseihin:
		points.push_back( glm::vec2(halfSize.x, halfSize.y) ); // oikea ylä
		points.push_back(glm::vec2(-halfSize.x, halfSize.y)); // vasen ylä
		points.push_back(glm::vec2(-halfSize.x, -halfSize.y)); // vasen ala
		points.push_back(glm::vec2(halfSize.x, -halfSize.y)); // oikea ala
		points.push_back(glm::vec2(halfSize.x, halfSize.y)); // oikea ylä

#if 0
		// Rotatoi kärkipisteet kulman verran
		auto rot = std::complex<float>(std::cos(angle), std::sin(angle));
		for (auto& p : points) {
			auto c = std::complex<float>(p.x, p.y);
			c = rot * c * rot;
			p.x = c.real();
			p.y = c.imag();
		}

		// TODO: Siirrä kärkipisteet paikoilleen
		for (auto& p : points) {
			p = p + position;
		}

#else 
		// TODO: Sama käyttäen model matriisia:
		auto model = getWorldTansform();
		for (auto& p : points) {
			// muunna ensin p glm-vec4:ksi ja sitten kerro matriisin läpi
			auto newP = model * glm::vec4(p.x, p.y, 0, 1);
			p.x = newP.x;
			p.y = newP.y;
		}
#endif

		// Muunna points, mikroplot tietotyypeiksi:
		std::vector<mikroplot::vec2> verts;
		for (const auto& v : points) {
			verts.push_back({v.x, v.y});
		}

		return verts;
	}

	void render(auto& window) const {
		window.drawLines(getVertices());
	}
};



// Mikropolot: https://github.com/Miceroy/mikroplot
int main() {
	Box box;
	box.position.x = 3.0f;
	box.position.y = 1.0f;
	box.halfSize.x = 1.8f;
	box.halfSize.y = 1.0f;


	Box rightFrontTire;
	rightFrontTire.position.x = 1.0f;
	rightFrontTire.position.y = -1.0f;
	rightFrontTire.halfSize.x = 0.4f;
	rightFrontTire.halfSize.y = 0.20f;
	rightFrontTire.parent = &box; // boxin pointteri on tämän parent objekti

	Box leftFrontTire;
	leftFrontTire.position.x = 1.0f;
	leftFrontTire.position.y = 1.0f;
	leftFrontTire.halfSize.x = 0.4f;
	leftFrontTire.halfSize.y = 0.20f;
	leftFrontTire.parent = &box; // boxin pointteri on tämän parent objekti

	Box rightBackTire;
	rightBackTire.position.x = -1.0f;
	rightBackTire.position.y = -1.2f;
	rightBackTire.halfSize.x = 0.4f;
	rightBackTire.halfSize.y = 0.35f;
	rightBackTire.parent = &box; // boxin pointteri on tämän parent objekti

	Box leftBackTire;
	leftBackTire.position.x = -1.0f;
	leftBackTire.position.y = 1.2f;
	leftBackTire.halfSize.x = 0.4f;
	leftBackTire.halfSize.y = 0.35f;
	leftBackTire.parent = &box; // boxin pointteri on tämän parent objekti

	mikroplot::Window window(1024, 1024, "Car physics demo");
	mikroplot::Timer timer;
	while (false == window.shouldClose()) {

		float dRotation = window.getKeyState(mikroplot::KeyCodes::KEY_LEFT) - window.getKeyState(mikroplot::KeyCodes::KEY_RIGHT);
		float dSpeed = window.getKeyState(mikroplot::KeyCodes::KEY_UP) - window.getKeyState(mikroplot::KeyCodes::KEY_DOWN);


		// update:
		float deltaTime = timer.getDeltaTime();
		
		// Rotation:
		float w = 2.0f * 3.1415 * dRotation;
		box.angle += w * deltaTime;

		// Linear velocity:
		
		// Kokonaiskiihtyvyys on kokonaisvoima jaettuna massalla (a = F/m)
		auto totalForce = rotatePoint(box.angle, glm::vec2(100.0f*dSpeed,0));

		// glm::dot(box.velocity, box.velocity)  == box.velocity^2
		const float airResistanceFactor = 0.1f;

		// jos nopeutta on olemassa, niin laske mukaan myös ilmanvastus
		if (glm::dot(box.velocity, box.velocity) > 0.001f) {
			glm::vec2 airResistanceForce = -glm::normalize(box.velocity) * glm::dot(box.velocity, box.velocity) * airResistanceFactor;
			totalForce += airResistanceForce;

			// Yleisesti kaaava vaimennukselle:
			// ,jossa 0.1 = vakiovaimennus
			// ,jossa 0.2 * glm::length(box.velocity) = lineaarinen vaimennus (nopeudesta riippuvainen)
			// , 0.3 * glm::dot(box.velocity, box.velocity) = Neliöllinen vaimennus (nopeuden neliöstä riippuvainen)
			// totalForce = 0.1 + 0.2 * glm::length(box.velocity) + 0.3 * glm::dot(box.velocity, box.velocity);

			// TODO: Lisää autolle sivusuunnassa kitkaa...

			// Pyritä nopeusvektori auton rotaation verran, jotta se saadaan ikäänkuin x-akselin suuntaiseksi
			auto velocityInCarCoords = rotatePoint(-box.angle, box.velocity);
			velocityInCarCoords.y *= 0.95f;
			// Uusi nopeus saadaan pyörittämällä nopeusektori takaisin alkup asentoon:
			box.velocity = rotatePoint(box.angle, velocityInCarCoords);
		}

		auto acceleration = totalForce / box.mass;

		// Integroi uusi nopeus kiihtyvyydestä:
		box.velocity += acceleration * deltaTime;
		// Integroi uusi paikka nopedesta:
		box.position += box.velocity * deltaTime;

		printf("Vauhti: %2.2f\n", glm::length(box.velocity));

		// Clear screen and draw coordinate axis:
		window.setScreen(-30, 30, -30, 30);
		window.drawAxis();

		// Renderöi auton runko + 4 rengasta:
		box.render(window);
		rightFrontTire.render(window);
		leftFrontTire.render(window);
		rightBackTire.render(window);
		leftBackTire.render(window);

		// swap buffers:
		window.update();
	}
	return 0;
}