#pragma once
// ICOM 契約：模組之間只傳這些資料，不共用內部變數
enum Phase { SEARCH, LOCK, TRACK, LOST };
enum CmdKind { CMD_STOP, CMD_RUN, CMD_SERVICE };
struct Command   { CmdKind kind; char code; };             // A1 → A0、A5
struct Sample    { int angle, mm; };                       // A2 → A3
struct Candidate { bool found; int angle, range; };        // A31 → A32
struct Window    { int left, right, step, pos, dir; };     // A33 → A2
struct Track     { Phase phase; int center, range; };      // A32 → A33、A4
struct Row       { char mode; Sample s; bool passEnd; Track t; int gate; bool valid; }; // A3 → A4
