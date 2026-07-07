#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include "formula_parser.h"

// Pre-built formula bank as token arrays
// Each entry: null-terminated list of token strings
struct FormulaEntry {
  const char* toks[12]; // max 11 tokens + nullptr
  uint8_t difficulty;   // 0=easy 1=medium 2=hard
};

static const FormulaEntry FORMULA_BANK[] = {
  // easy (single var or one op)
  {{"A", nullptr},                                        0},
  {{"B", nullptr},                                        0},
  {{"C", nullptr},                                        0},
  {{"A","COMPL", nullptr},                                0},
  {{"B","COMPL", nullptr},                                0},
  {{"C","COMPL", nullptr},                                0},
  {{"A","UNION","B", nullptr},                            0},
  {{"A","UNION","C", nullptr},                            0},
  {{"B","UNION","C", nullptr},                            0},
  {{"A","INTER","B", nullptr},                            0},
  {{"A","INTER","C", nullptr},                            0},
  {{"B","INTER","C", nullptr},                            0},
  {{"A","DIFF","B", nullptr},                             0},
  {{"B","DIFF","A", nullptr},                             0},
  // medium
  {{"A","UNION","B","UNION","C", nullptr},                1},
  {{"A","INTER","B","INTER","C", nullptr},                1},
  {{"LPAREN","A","UNION","B","RPAREN","COMPL", nullptr},  1},
  {{"LPAREN","A","INTER","B","RPAREN","COMPL", nullptr},  1},
  {{"A","UNION","LPAREN","B","INTER","C","RPAREN", nullptr},1},
  {{"LPAREN","A","UNION","B","RPAREN","INTER","C", nullptr},1},
  {{"A","INTER","B","COMPL", nullptr},                    1},
  {{"A","COMPL","INTER","B", nullptr},                    1},
  {{"A","DIFF","LPAREN","B","UNION","C","RPAREN", nullptr},1},
  // hard
  {{"LPAREN","A","UNION","B","RPAREN","INTER","LPAREN","A","UNION","C","RPAREN", nullptr},2},
  {{"A","COMPL","UNION","B","COMPL", nullptr},            2},
  {{"LPAREN","A","INTER","B","RPAREN","UNION","LPAREN","B","INTER","C","RPAREN", nullptr},2},
};

static const int BANK_SIZE = sizeof(FORMULA_BANK)/sizeof(FORMULA_BANK[0]);

// Evaluate a FormulaEntry into a bitmask
uint8_t evalEntry(const FormulaEntry& fe) {
  // Build a JsonDocument from the entry
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  for (int i = 0; fe.toks[i] != nullptr; i++) arr.add(fe.toks[i]);
  String err;
  int r = evaluateFormula(arr, err);
  return (r < 0) ? 0 : (uint8_t)r;
}

struct QuizState {
  uint16_t id;
  uint8_t correctMask;
  uint8_t correctChoice;  // 0-3 index into choices[]
  uint8_t choiceMasks[4];
  const FormulaEntry* choiceEntries[4];
};

class QuizEngine {
public:
  int score = 0;
  int total = 0;

  // Generate a new question of given difficulty (0/1/2)
  // Fills qs and returns true
  bool newQuestion(uint8_t diff, QuizState& qs) {
    // Collect candidates of this difficulty
    int candidates[BANK_SIZE];
    int ncand = 0;
    for (int i = 0; i < BANK_SIZE; i++) {
      if (FORMULA_BANK[i].difficulty == diff) candidates[ncand++] = i;
    }
    if (ncand == 0) return false;

    // Pick random correct answer
    int ci = candidates[random(ncand)];
    const FormulaEntry* correct = &FORMULA_BANK[ci];
    uint8_t correctMask = evalEntry(*correct);

    // Pick 3 distractors with different masks
    uint8_t usedMasks[4] = {correctMask, 0xFF, 0xFF, 0xFF};
    const FormulaEntry* distractors[3];
    int nd = 0;
    int attempts = 0;
    while (nd < 3 && attempts < 100) {
      attempts++;
      int di = random(BANK_SIZE);
      if (di == ci) continue;
      uint8_t dm = evalEntry(FORMULA_BANK[di]);
      bool dup = false;
      for (int k = 0; k < nd+1; k++) if (usedMasks[k] == dm) { dup = true; break; }
      if (dup) continue;
      usedMasks[nd+1] = dm;
      distractors[nd] = &FORMULA_BANK[di];
      nd++;
    }
    if (nd < 3) return false; // couldn't find 3 distinct distractors

    // Shuffle into 4 positions
    int order[4] = {0,1,2,3};
    for (int i = 3; i > 0; i--) { int j = random(i+1); int tmp=order[i];order[i]=order[j];order[j]=tmp; }
    uint8_t correctPos = 0;
    int di2 = 0;
    for (int i = 0; i < 4; i++) {
      if (order[i] == 0) {
        qs.choiceEntries[i] = correct;
        qs.choiceMasks[i] = correctMask;
        correctPos = i;
      } else {
        qs.choiceEntries[i] = distractors[di2++];
        qs.choiceMasks[i] = evalEntry(*qs.choiceEntries[i]);
      }
    }

    qs.id = _nextId++;
    qs.correctMask = correctMask;
    qs.correctChoice = correctPos;
    _lastQs = qs;
    _hasQuestion = true;
    return true;
  }

  // Check answer, returns true if correct
  bool checkAnswer(uint16_t id, uint8_t choice) {
    if (!_hasQuestion || _lastQs.id != id) return false;
    total++;
    bool ok = (_lastQs.correctChoice == choice);
    if (ok) score++;
    return ok;
  }

  uint8_t lastCorrectChoice() { return _lastQs.correctChoice; }

private:
  uint16_t _nextId = 1;
  bool _hasQuestion = false;
  QuizState _lastQs;
};

// Build JSON representation of a FormulaEntry's tokens
void entryToJsonArray(const FormulaEntry& fe, JsonArray& arr) {
  for (int i = 0; fe.toks[i] != nullptr; i++) arr.add(fe.toks[i]);
}

String entryToString(const FormulaEntry& fe) {
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  entryToJsonArray(fe, arr);
  return tokensToString(arr);
}
