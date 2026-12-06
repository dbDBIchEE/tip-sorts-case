#pragma once

#include <SFML/Graphics.hpp>

#include <array>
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

    void selectAlgorithm(std::size_t index);
    void selectRightAlgorithm(std::size_t index);
    void toggleCompare();
    void toggleLarge();
    void setArrayType(ArrayType type);
    void changeArraySize(int direction);
    void newArray();
    void startPause();
    void stepForward();
    void stepBackward();
    void reset();
    void changeSpeed(int direction);

    void openInput();
    void applyInput();
    void cancelInput();

private:
    enum class Action {
        SelectAlgorithm, SelectRightAlgorithm, ToggleCompare, ToggleLarge, SetType, SizeDown,
        SizeUp, StartPause, StepBack, StepForward, Reset, NewArray, OpenInput, SpeedDown,
        SpeedUp, ApplyInput, CancelInput
    };

    enum class Visibility { Always, SingleOnly, CompareOnly };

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
        Visibility visibility;
    };

    struct Lane {
        std::size_t algorithm = 0;
        StepLog log;
        ArrayModel model;
        std::unique_ptr<PlaybackController> playback;
        std::vector<std::string> descriptionLines;
        std::string complexityLine;
    };

    void rebuild();
    void layoutButtons();
    void onClick(int x, int y);
    bool clickIn(const std::vector<Button>& list, int x, int y);
    void execute(const Button& button);
    bool isSelected(const Button& button) const;
    bool isEnabled(const Button& button) const;
    std::string labelFor(const Button& button) const;
    std::vector<std::string> wrap(const std::string& text, float maxWidth, unsigned size) const;
    void handleText(unsigned code);
    void pasteText();

    std::size_t laneCount() const;
    Region barsRegion(std::size_t lane) const;
    bool anyLaneIn(PlaybackState state) const;
    bool allLanesIn(PlaybackState state) const;

    void render(sf::RenderWindow& window, int fps);
    void drawSingleInfo(sf::RenderWindow& window);
    void drawCompareInfo(sf::RenderWindow& window);
    void drawCompareTable(sf::RenderWindow& window);

    Visualizer visualizer_;
    ArrayGenerator generator_;
    std::vector<std::unique_ptr<Sorter>> sorters_;
    ArrayType arrayType_ = ArrayType::Random;
    std::size_t arraySize_ = 50;
    bool customArray_ = false;
    bool compareMode_ = false;
    bool large_ = false;
    bool windowDirty_ = false;

    std::vector<int> original_;
    std::array<Lane, 2> lanes_;

    std::vector<Button> buttons_;
    std::vector<Button> rightButtons_;
    std::vector<Button> inputButtons_;
    std::vector<Label> labels_;
    float sizeTextX_ = 0.0f;
    float speedTextX_ = 0.0f;

    bool inputMode_ = false;
    std::string inputText_;
    std::string inputError_;
    double uiTime_ = 0.0;
};

}  // namespace sortviz