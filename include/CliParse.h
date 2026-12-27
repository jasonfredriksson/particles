#pragma once

// Parse a base-10 unsigned integer. Rejects empty strings, signs, junk, and overflow.
bool parseUnsigned(const char* text, unsigned int& out);
