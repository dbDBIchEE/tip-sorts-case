#pragma once

#include <SFML/Graphics.hpp>

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "sortviz/ArrayGenerator.h"
#include "sortviz/ArrayModel.h"
#include "sortviz/PlaybackController.h"
#include "sortviz/Sorter.h"
#include "sortviz/StepLog.h"
#include "sortviz/Visualizer.h"

namespace sortviz {

class Controller {
public:
    Controller();

    int run();

    // Команды пользователя
    void selectAlgorithm(std::size_t index);
    void setArrayType(ArrayType type);
    void changeArraySize(int direction);
    void newArray();
    void startPause();
    void stepForward();
    void stepBackward();
    void reset();
    void changeSpeed(int direction);

    // Ручной ввод массива
    void openInput();
    void applyInput();
    void cancelInput();

private:
    enum class Action {
        SelectAlgorithm, SetType, SizeDown, SizeUp, StartPause,
        StepBack, StepForward, Reset, NewArray, OpenInput, SpeedDown, SpeedUp,
        ApplyInput, CancelInput
    };

    struct Button {
        Region rect;
        std::string label;
        Action action;
        int arg;
    };

    struct Label {
        float x;
        float y;
        std::string text;
    };

    void rebuild();
    void layoutButtons();
    void onClick(int x, int y);
    void execute(const Button& button);
    bool isSelected(const Button& button) const;
    bool isEnabled(const Button& button) const;
    std::string labelFor(const Button& button) const;
    std::vector<std::string> wrap(const std::string& text, float maxWidth, unsigned size) const;
    void handleText(unsigned code);
    void pasteText();
    void render(sf::RenderWindow& window, int fps);

    Visualizer visualizer_;
    ArrayGenerator generator_;
    std::vector<std::unique_ptr<Sorter>> sorters_;
    std::size_t algorithm_ = 0;
    ArrayType arrayType_ = ArrayType::Random;
    std::size_t arraySize_ = 50;
    bool customArray_ = false;  // массив введён вручную

    std::vector<int> original_;
    StepLog log_;
    ArrayModel model_;
    std::unique_ptr<PlaybackController> playback_;

    std::vector<Button> buttons_;
    std::vector<Button> inputButtons_;
    std::vector<Label> labels_;
    float sizeTextX_ = 0.0f;
    float speedTextX_ = 0.0f;
    std::vector<std::string> descriptionLines_;
    std::string complexityLine_;

    bool inputMode_ = false;
    std::string inputText_;
    std::string inputError_;
    double uiTime_ = 0.0;
};

}  // namespace sortviz