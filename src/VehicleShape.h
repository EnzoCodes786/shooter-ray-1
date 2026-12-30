#pragma once
#include "MeshBuilder.h"
// Cross-section of a body at one position along its length. cabin: windows beside it; screen: windscreen glass to the next station.
struct BodyStation { float z, w, y0, belt, top, rw; bool cabin = false, screen = false; };
void LoftBody(MeshBuilder& mb, const std::vector<BodyStation>& st, Mat m, Color paint, float rough, bool burnt);
void Wheel(MeshBuilder& mb, float x, float z, float r, float width, bool burnt); // with a dark wheel arch behind it
