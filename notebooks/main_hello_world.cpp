<<<<<<< HEAD
int main() {
=======
#include <stdio.h>
#include <mikroplot/window.h>

// Mikropolot: https://github.com/Miceroy/mikroplot
int main() {
	mikroplot::Window window(800, 800, "Hello window!");
	while (false == window.shouldClose()) {
		window.setScreen(-10, 10, -10, 10);
		window.drawAxis();
		window.drawCircle({ 0,0 }, 3.0f);
		window.update();
	}
>>>>>>> ca7143b5ba4a409db0c4c93b76dafb95684e861d
	return 0;
}