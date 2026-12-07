#ifndef PATH_MEMORY_H
#define PATH_MEMORY_H

// ================================================================
//  PATH_MEMORY.H
//  Records which turn was taken at each junction.
//  On backtrack, pops the last entry and takes the opposite turn.
//  Stack persists across power cycles via Preferences NVS.
//
//  Turn codes stored in the stack:
//    'S' = went straight
//    'L' = turned left
//    'R' = turned right
//    'U' = U-turned (dead end)
// ================================================================

#include "Globals.h"
#include "Robot_Config.h"

// ---------------- STACK ----------------
char  path_stack[PATH_MEMORY_DEPTH];
int   path_depth = 0;

// ---------------- PUSH ----------------
void path_push(char turn) {
  if (path_depth < PATH_MEMORY_DEPTH) {
    path_stack[path_depth++] = turn;
    Serial.print("Path push: ");
    Serial.print(turn);
    Serial.print("  depth=");
    Serial.println(path_depth);
  }
}

// ---------------- POP ----------------
// Returns the last turn taken, or '\0' if stack empty.
char path_pop() {
  if (path_depth > 0) {
    return path_stack[--path_depth];
  }
  return '\0';
}

// ---------------- PEEK ----------------
char path_peek() {
  if (path_depth > 0) return path_stack[path_depth - 1];
  return '\0';
}

// ---------------- OPPOSITE ----------------
// Returns the opposite direction to backtrack through a junction.
char path_opposite(char turn) {
  switch (turn) {
    case 'L': return 'R';
    case 'R': return 'L';
    case 'S': return 'U'; // went straight → reverse means U-turn to go back
    case 'U': return 'S';
    default:  return 'S';
  }
}

// ---------------- CLEAR ----------------
void path_clear() {
  path_depth = 0;
  Serial.println("Path memory cleared");
}

// ---------------- SAVE to NVS ----------------
void path_save() {
  preferences.begin("LFR_path", false);
  preferences.putInt("depth", path_depth);
  for (int i = 0; i < path_depth; i++) {
    preferences.putInt(("p" + String(i)).c_str(), (int)path_stack[i]);
  }
  preferences.end();
}

// ---------------- LOAD from NVS ----------------
void path_load() {
  preferences.begin("LFR_path", true);
  path_depth = preferences.getInt("depth", 0);
  if (path_depth > PATH_MEMORY_DEPTH) path_depth = 0; // safety
  for (int i = 0; i < path_depth; i++) {
    path_stack[i] = (char)preferences.getInt(("p" + String(i)).c_str(), 'S');
  }
  preferences.end();
  Serial.print("Path loaded, depth=");
  Serial.println(path_depth);
}

// ---------------- STACK STRING (for web UI) ----------------
String path_to_string() {
  String out = "";
  for (int i = 0; i < path_depth; i++) out += path_stack[i];
  return out;
}

#endif
