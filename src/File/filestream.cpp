#include "../include/File/filestream.h"

namespace fm {
    FileError HandleError(FileError error, int line, const char* file) {
        std::cerr << "Error has been thrown at line " << line << " in file " << file << " : \n[ERROR] " << ERROR_MSG.at(error) << std::endl;
        return error;
    }

    BaseFile::BaseFile(const char *filepath, FileMode mode) {
        FileError error = BaseFile::open(filepath, mode);
        if (error != FileError::OK) {
            HANDLE_ERROR(error);
        }
    }

    FileError BaseFile::open(const char *filepath, FileMode mode) {
        _filepath = filepath;
        _mode = mode;

        FileError error = SafeOpenFile(_filepath, MODE.at(_mode), &_pFile);
        if (error != FileError::OK) {
            return HANDLE_ERROR(error);
        }
        return FileError::OK;
    }

    FileError BaseFile::close() {
        FileError error = static_cast<FileError>(fclose(_pFile));
        if (error != FileError::OK) {
            return HANDLE_ERROR(error);
        }
        return FileError::OK;
    }

    bool FileStream::end_of_file(uint64_t position) {
        FileError error = static_cast<FileError>(fseek(_pFile, position, SEEK_SET));
        if (error != FileError::OK) return true;
        return feof(_pFile);
    }

    FileError FileStream::read(void* pBuffer, uint64_t byte_size, uint64_t start)
    {
        FileError error = static_cast<FileError>(fseek(_pFile, start, SEEK_SET));
        if (error != FileError::OK) {
            return HANDLE_ERROR(error);
        }

        if (fread(pBuffer, byte_size, 1, _pFile) != 1) {
            return HANDLE_ERROR(FileError::READ_ERROR);
        }
        return FileError::OK;
    }

    FileError FileStream::write(const void *buffer, uint64_t byte_size, uint64_t start) {
        FileError error = static_cast<FileError>(fseek(_pFile, start, SEEK_SET));
        if (error != FileError::OK) {
            return HANDLE_ERROR(error);
        }

        if (fwrite(buffer, byte_size, 1, _pFile) != 1) {
            return HANDLE_ERROR(FileError::WRITE_ERROR);
        }
        return FileError::OK;
    }

    FileError FileStream::create(const char *filepath, uint64_t byte_size) {
        BaseFile::open(filepath, FileMode::CLEAR_AND_WRITE);
        return FileError::OK;
    }

    uint64_t FileBuffer::get_file_byte_size() const {
        if (_bufferSize != 0) {
            return _bufferSize;
        }
        uint64_t size = 0;
        while (fgetc(_pFile) != EOF) {
            ++size;
        }
        return size;
    }

    FileError FileBuffer::open(const char *filepath, FileMode mode) {
        if (_pFile != nullptr) {
            close();
        }

        FileError error = BaseFile::open(filepath, mode);
        if (error != FileError::OK)
            return error;

        _bufferSize = get_file_byte_size();
        _buffer = new uint8_t[_bufferSize];

        if (_mode != FileMode::CLEAR_AND_WRITE) {
            error = static_cast<FileError>(fseek(_pFile, 0, SEEK_SET));
            if (error != FileError::OK) {
                return HANDLE_ERROR(error);
            }
            if (fread(_buffer, _bufferSize, 1, _pFile) != 1) {
                return HANDLE_ERROR(FileError::READ_ERROR);
            }
        }

        return FileError::OK;
    }

    FileError FileBuffer::close() {
        if (_pFile == nullptr) {
            return HANDLE_ERROR(FileError::FILE_NOT_OPENED);
        }
        if (_mode != FileMode::READ) {
            FileError error = static_cast<FileError>(fseek(_pFile, 0, SEEK_SET));
            if (error != FileError::OK) {
                return HANDLE_ERROR(error);
            }
            if (fwrite(_buffer, _bufferSize, 1, _pFile) != 1) {
                return HANDLE_ERROR(FileError::WRITE_ERROR);
            }
        }
        return BaseFile::close();
    }

    bool FileBuffer::end_of_file(uint64_t position) {
        return position >= _bufferSize;
    }

    FileError FileBuffer::read(void* pBuffer, uint64_t byte_size, uint64_t start) {
        if (_pFile == nullptr) {
            return HANDLE_ERROR(FileError::FILE_NOT_OPENED);
        }
        if (_buffer == nullptr) {
            return HANDLE_ERROR(FileError::BUFFER_UNINITIALIZED);
        }

        std::memcpy(pBuffer, _buffer + start, byte_size);
        if (start + byte_size > _bufferSize) {
            return HANDLE_ERROR(FileError::OUT_OF_BOUNDS);
        }

        return FileError::OK;
    }

    FileError FileBuffer::write(const void *buffer, uint64_t byte_size, uint64_t start) {
        if (_pFile == nullptr) {
            return HANDLE_ERROR(FileError::FILE_NOT_OPENED);
        }
        if (buffer == nullptr) {
            return HANDLE_ERROR(FileError::INVALID_ARG);
        }

        if (_buffer == nullptr) {
            _bufferSize = start + byte_size;
            _buffer = new uint8_t[start + byte_size];
        }

        if (start + byte_size > _bufferSize) {
            uint64_t new_buffer_size = start + byte_size;
            uint8_t* new_buffer = new uint8_t[new_buffer_size];

            std::memcpy(new_buffer, _buffer, _bufferSize);
            delete[] _buffer;
            _buffer = new_buffer;
            _bufferSize = new_buffer_size;
        }

        std::memcpy(_buffer + start, buffer, byte_size);

        return FileError::OK;
    }

    FileError FileBuffer::create(const char* filepath, uint64_t byte_size) {
        BaseFile::open(filepath, FileMode::CLEAR_AND_WRITE);
        _bufferSize = byte_size;
        _buffer = new uint8_t[_bufferSize];
        return FileError::OK;
    }

} // fm