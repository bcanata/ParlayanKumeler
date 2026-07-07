#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include "led_controller.h"

// Token types sent from UI as strings
enum TokType { T_A, T_B, T_C, T_UNION, T_INTER, T_DIFF, T_COMPL, T_LPAREN, T_RPAREN, T_EOF, T_ERR };

struct Tok { TokType type; };

// Parse context
struct Parser {
  const JsonArray* toks;
  int pos;
  String error;

  TokType peek() {
    if (pos >= (int)toks->size()) return T_EOF;
    return _toType((*toks)[pos].as<const char*>());
  }
  TokType consume() {
    TokType t = peek();
    pos++;
    return t;
  }

  // evaluate for one region given A,B,C
  // Returns -1 on error
  int eval(bool a, bool b, bool c, String& err) {
    pos = 0; error = "";
    int r = _parseUnion(a, b, c);
    if (error.length()) { err = error; return -1; }
    if (peek() != T_EOF) { err = "Beklenmeyen token"; return -1; }
    return r;
  }

private:
  static TokType _toType(const char* s) {
    if (!s) return T_ERR;
    if (strcmp(s,"A")==0)      return T_A;
    if (strcmp(s,"B")==0)      return T_B;
    if (strcmp(s,"C")==0)      return T_C;
    if (strcmp(s,"UNION")==0)  return T_UNION;
    if (strcmp(s,"INTER")==0)  return T_INTER;
    if (strcmp(s,"DIFF")==0)   return T_DIFF;
    if (strcmp(s,"COMPL")==0)  return T_COMPL;
    if (strcmp(s,"LPAREN")==0) return T_LPAREN;
    if (strcmp(s,"RPAREN")==0) return T_RPAREN;
    return T_ERR;
  }

  // union/diff: lowest precedence
  int _parseUnion(bool a, bool b, bool c) {
    int left = _parseInter(a, b, c);
    if (error.length()) return -1;
    while (peek() == T_UNION || peek() == T_DIFF) {
      TokType op = consume();
      int right = _parseInter(a, b, c);
      if (error.length()) return -1;
      if (op == T_UNION) left = left || right;
      else               left = left && !right; // A - B = A ∩ B'
    }
    return left;
  }

  // intersection
  int _parseInter(bool a, bool b, bool c) {
    int left = _parseCompl(a, b, c);
    if (error.length()) return -1;
    while (peek() == T_INTER) {
      consume();
      int right = _parseCompl(a, b, c);
      if (error.length()) return -1;
      left = left && right;
    }
    return left;
  }

  // complement (postfix ′): parsed as prefix applied to primary
  // We handle it by: after parsing a primary, check for COMPL tokens
  int _parseCompl(bool a, bool b, bool c) {
    // COMPL can be prefix (rare usage) — treated as prefix NOT
    bool negate = false;
    if (peek() == T_COMPL) { consume(); negate = true; }
    int val = _parsePrimary(a, b, c);
    if (error.length()) return -1;
    // postfix COMPL (standard usage: A′)
    while (peek() == T_COMPL) { consume(); val = !val; }
    if (negate) val = !val;
    return val;
  }

  int _parsePrimary(bool a, bool b, bool c) {
    TokType t = peek();
    if (t == T_A) { consume(); return a; }
    if (t == T_B) { consume(); return b; }
    if (t == T_C) { consume(); return c; }
    if (t == T_LPAREN) {
      consume();
      int val = _parseUnion(a, b, c);
      if (error.length()) return -1;
      if (peek() != T_RPAREN) { error = "Kapanış parantezi eksik"; return -1; }
      consume();
      return val;
    }
    error = "Beklenmeyen token veya boş ifade";
    return -1;
  }
};

// Evaluate a JSON token array against all 7 regions
// Returns bitmask (bit i = region i lit), or -1 on parse error
int evaluateFormula(const JsonArray& tokens, String& errOut) {
  if (tokens.size() == 0) { errOut = "Formül boş"; return -1; }
  Parser p;
  p.toks = &tokens;
  int mask = 0;
  for (int i = 0; i < 7; i++) {
    p.pos = 0; p.error = "";
    int r = p.eval(REGION_ABC[i][0], REGION_ABC[i][1], REGION_ABC[i][2], errOut);
    if (r < 0) return -1;
    if (r) mask |= (1 << i);
  }
  return mask;
}

// Helper: produce display string from token array
String tokensToString(const JsonArray& tokens) {
  String s;
  for (JsonVariantConst v : tokens) {
    const char* t = v.as<const char*>();
    if      (strcmp(t,"A")==0)     s += "A";
    else if (strcmp(t,"B")==0)     s += "B";
    else if (strcmp(t,"C")==0)     s += "C";
    else if (strcmp(t,"UNION")==0) s += "∪";
    else if (strcmp(t,"INTER")==0) s += "∩";
    else if (strcmp(t,"DIFF")==0)  s += "−";
    else if (strcmp(t,"COMPL")==0) s += "′";
    else if (strcmp(t,"LPAREN")==0)s += "(";
    else if (strcmp(t,"RPAREN")==0)s += ")";
    s += " ";
  }
  s.trim();
  return s;
}
