#pragma once
// FS.h of the simulator: files that live in memory.
#include <Arduino.h>
#include <memory>

#define FILE_READ  "r"
#define FILE_WRITE "w"

namespace fs {

struct Node;                            // a file or a folder, see ../board.cpp

class File : public Stream {
public:
    File() = default;
    File(const std::string& path, std::shared_ptr<Node> node, bool writable) : _path(path), _node(node), _writable(writable) {}
    explicit operator bool() const { return _node != nullptr; }

    const char* name() const;
    const char* path() const { return _path.c_str(); }
    bool        isDirectory() const;
    size_t      size() const;
    size_t      position() const { return _position; }
    bool        seek(uint32_t position);
    File        openNextFile();
    void        close() { _node.reset(); }

    int    available() override { return (int)(size() - _position); }
    int    read() override;
    size_t read(uint8_t* out, size_t size);
    int    peek() override;
    String readString();
    size_t write(uint8_t c) override { return write(&c, 1); }
    size_t write(const uint8_t* data, size_t size) override;
    using Print::write;

private:
    std::string           _path;
    std::shared_ptr<Node> _node;
    size_t                _position = 0, _child = 0;
    bool                  _writable = false;
};

class FS {
public:
    File open(const char* path, const char* mode = FILE_READ);
    File open(const String& path, const char* mode = FILE_READ) { return open(path.c_str(), mode); }
    bool exists(const char* path);
    bool exists(const String& path) { return exists(path.c_str()); }
    bool mkdir(const char* path);
    bool remove(const char* path);
};

}  // namespace fs

using fs::File;
using fs::FS;
