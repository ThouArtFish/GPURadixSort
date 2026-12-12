#include <BaseStateClass.hpp>
#include <states/MainStateClass.hpp>

int main() {
	TAGBaseState::initGame(TAGBaseState::GameInitializer(1280, 720, "GPURadixSort"));

	TAGResourceManager::asset_path = "../../include";
	TAGBaseState::setWindowClearColour({ 0.306f, 0.176f, 0.839f });

	TAGBaseState::addState<MainState>("MAIN");

	return TAGBaseState::runGame();
}