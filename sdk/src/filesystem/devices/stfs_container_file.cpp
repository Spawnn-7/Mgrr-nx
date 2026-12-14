/**
 ******************************************************************************
 * Xenia : Xbox 360 Emulator Research Project                                 *
 ******************************************************************************
 * Copyright 2014 Ben Vanik. All rights reserved.                             *
 * Released under the BSD license - see LICENSE in the root for more details. *
 ******************************************************************************
 *
 * @modified    Tom Clay, 2026 - Adapted for ReXGlue runtime
 */

#include <rex/filesystem/devices/stfs_container_device.h>
#include <rex/filesystem/devices/stfs_container_entry.h>
#include <rex/filesystem/devices/stfs_container_file.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <mutex>

#include <rex/math.h>

namespace rex::filesystem {

constexpr size_t kReadAhead = 256 * 1024;

StfsContainerFile::StfsContainerFile(uint32_t file_access, StfsContainerEntry* entry)
    : File(file_access, entry), entry_(entry) {}

StfsContainerFile::~StfsContainerFile() = default;

void StfsContainerFile::Destroy() {
  delete this;
}

size_t StfsContainerFile::ReadRuns(uint8_t* out, size_t byte_offset, size_t length) {
  const auto& list = entry_->block_list();
  size_t i = 0;
  size_t src_offset = 0;
  if (cursor_index_ < list.size() && cursor_offset_ <= byte_offset) {
    i = cursor_index_;
    src_offset = cursor_offset_;
  }
  while (i < list.size() && src_offset + list[i].length <= byte_offset) {
    src_offset += list[i].length;
    ++i;
  }

  size_t done = 0;
  size_t pos = byte_offset;
  size_t remaining = length;
  while (i < list.size() && remaining > 0) {
    const auto& first = list[i];
    const size_t in_first = pos > src_offset ? pos - src_offset : 0;
    size_t run = first.length - in_first;
    for (size_t k = i; run < remaining && k + 1 < list.size() &&
                       list[k + 1].file == list[k].file &&
                       list[k + 1].offset == list[k].offset + list[k].length;
         ++k) {
      run += list[k + 1].length;
    }
    const size_t read_length = std::min(run, remaining);
    const size_t num_read = static_cast<StfsContainerDevice*>(entry_->device())
                                ->ReadAt(first.file, first.offset + in_first, out + done, read_length);

    done += num_read;
    pos += num_read;
    remaining -= num_read;
    while (i < list.size() && src_offset + list[i].length <= pos) {
      src_offset += list[i].length;
      ++i;
    }
    if (num_read != read_length) {
      break;
    }
  }
  cursor_index_ = i;
  cursor_offset_ = src_offset;
  return done;
}

// ds3-nx (port 57): serialize STFS reads across threads sharing the device's FILE* handles.
static std::mutex g_stfs_read_mutex;

X_STATUS StfsContainerFile::ReadSync(std::span<uint8_t> buffer, size_t byte_offset,
                                     size_t* out_bytes_read) {
  std::lock_guard<std::mutex> lock(g_stfs_read_mutex);
  *out_bytes_read = 0;
  if (byte_offset >= entry_->size()) {
    return X_STATUS_END_OF_FILE;
  }

  const size_t length = std::min(buffer.size(), entry_->size() - byte_offset);
  if (!length) {
    return X_STATUS_SUCCESS;
  }
  if (length >= kReadAhead) {
    *out_bytes_read = ReadRuns(buffer.data(), byte_offset, length);
  } else {
    const bool held = byte_offset >= read_ahead_offset_ && length <= read_ahead_.size() &&
                      byte_offset - read_ahead_offset_ <= read_ahead_.size() - length;
    if (!held) {
      read_ahead_.resize(std::min(kReadAhead, entry_->size() - byte_offset));
      read_ahead_.resize(ReadRuns(read_ahead_.data(), byte_offset, read_ahead_.size()));
      read_ahead_offset_ = byte_offset;
    }
    const size_t from = byte_offset - read_ahead_offset_;
    const size_t n = from < read_ahead_.size() ? std::min(length, read_ahead_.size() - from) : 0;
    std::memcpy(buffer.data(), read_ahead_.data() + from, n);
    *out_bytes_read = n;
  }

  return X_STATUS_SUCCESS;
}

}  // namespace rex::filesystem
