#include <iostream>
#include "repl/repl.h"

int main() {
	auto repl = Executor::REPL();

	repl.Run();
	return EXIT_SUCCESS;
}