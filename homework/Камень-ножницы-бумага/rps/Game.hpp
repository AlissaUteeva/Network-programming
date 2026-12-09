#pragma once

// Общая логика игры "Камень-ножницы-бумага" для клиента и сервера.
//
// Протокол (обычный текст):
//   клиент -> сервер : один символ жеста  "R" | "P" | "S"
//   сервер -> клиент : "<СОСТОЯНИЕ> <ЖЕСТ_СОПЕРНИКА>", например "WIN S"
//                      СОСТОЯНИЕ = WIN | LOSE | DRAW
//                      либо "ERROR <текст>", если что-то пошло не так

#include <algorithm>
#include <cctype>
#include <optional>
#include <string>

enum class Gesture
{
    Rock,
    Paper,
    Scissors
};

enum class Outcome
{
    Win,
    Lose,
    Draw
};

// Жест -> символ для передачи по сети
inline char toCode(Gesture g)
{
    switch (g)
    {
    case Gesture::Rock:  return 'R';
    case Gesture::Paper: return 'P';
    default:             return 'S';
    }
}

// Жест -> название для вывода
inline std::string toName(Gesture g)
{
    switch (g)
    {
    case Gesture::Rock:  return "Rock";
    case Gesture::Paper: return "Paper";
    default:             return "Scissors";
    }
}

// Разбор ввода: число (1/2/3), первая буква (r/p/s) или слово целиком
inline std::optional<Gesture> parseGesture(std::string text)
{
    // Убираем пробелы и переводы строк по краям
    auto notSpace = [](unsigned char c) { return !std::isspace(c); };
    text.erase(text.begin(), std::find_if(text.begin(), text.end(), notSpace));
    text.erase(std::find_if(text.rbegin(), text.rend(), notSpace).base(), text.end());

    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (text == "1" || text == "r" || text == "rock")     return Gesture::Rock;
    if (text == "2" || text == "p" || text == "paper")    return Gesture::Paper;
    if (text == "3" || text == "s" || text == "scissors") return Gesture::Scissors;

    return std::nullopt;
}

// Результат для игрока с жестом `mine` против жеста `other`
inline Outcome judge(Gesture mine, Gesture other)
{
    if (mine == other) return Outcome::Draw;

    bool win = (mine == Gesture::Rock     && other == Gesture::Scissors) ||
               (mine == Gesture::Scissors && other == Gesture::Paper)    ||
               (mine == Gesture::Paper    && other == Gesture::Rock);

    return win ? Outcome::Win : Outcome::Lose;
}

inline std::string toString(Outcome o)
{
    switch (o)
    {
    case Outcome::Win:  return "WIN";
    case Outcome::Lose: return "LOSE";
    default:            return "DRAW";
    }
}
