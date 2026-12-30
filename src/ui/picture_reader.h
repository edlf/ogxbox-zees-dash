#ifndef PICTURE_READER_H_
#define PICTURE_READER_H_

#include <string>
#include <vector>

// A picture's whole file, for Image. Returns why it can't be shown, empty if it
// can: it has to fit in the memory that is free, unpacked too.
std::string ReadPictureFile(const std::string &path, std::vector<unsigned char> &data);

#endif // PICTURE_READER_H_
