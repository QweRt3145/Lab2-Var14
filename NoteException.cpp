#include "NoteException.h"

NoteException::NoteException(ErrorCode code, const std::string& message)
    : code_(code), message_(message) {}

NoteException::~NoteException() noexcept {}

const char* NoteException::what() const noexcept {
    return message_.c_str();
}

ErrorCode NoteException::getCode() const {
    return code_;
}
