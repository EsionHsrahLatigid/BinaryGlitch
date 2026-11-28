#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <filesystem>
#include <memory>
#include <vector>

namespace bg
{
class ByteSource
{
public:
    using ByteData = std::vector<uint8_t>;

    void setData (std::shared_ptr<const ByteData> newData)
    {
        slots[writerSlot] = std::move(newData);
        writerSlot = publishedSlot.exchange(writerSlot | pending, std::memory_order_acq_rel) & slotMask;
    }

    // Audio thread only. The returned data remains alive until the next read.
    const ByteData* getAudioData() noexcept
    {
        if ((publishedSlot.load(std::memory_order_acquire) & pending) != 0)
            readerSlot = publishedSlot.exchange(readerSlot, std::memory_order_acq_rel) & slotMask;
        return slots[readerSlot].get();
    }

    void clear()
    {
        setData({});
    }

    static std::shared_ptr<const ByteData> loadFileToMemory (const juce::File& file,
                                                            size_t maxBytes,
                                                            juce::String* outError = nullptr)
    {
        std::error_code fileError;
        if (! std::filesystem::is_regular_file (
                std::filesystem::u8path (file.getFullPathName().toStdString()), fileError))
        {
            if (outError) *outError = "Choose an existing regular file.";
            return {};
        }

        juce::FileInputStream fis (file);
        if (! fis.openedOk())
        {
            if (outError) *outError = "Could not open file.";
            return {};
        }

        const int64 fileSize = fis.getTotalLength();
        if (fileSize <= 0)
        {
            if (outError) *outError = "Empty file.";
            return {};
        }

        const size_t toRead = static_cast<size_t>(juce::jmin<int64>(fileSize, static_cast<int64>(maxBytes)));
        auto bytes = std::make_shared<ByteData>();
        bytes->resize(toRead);

        const int actuallyRead = fis.read (bytes->data(), static_cast<int>(toRead));
        if (actuallyRead <= 0)
        {
            if (outError) *outError = "Could not read file.";
            return {};
        }

        bytes->resize(static_cast<size_t>(actuallyRead));
        return bytes;
    }

private:
    static constexpr unsigned slotMask = 3;
    static constexpr unsigned pending = 4;
    static_assert(std::atomic<unsigned>::is_always_lock_free);

    // The serialized writer, audio reader, and handoff each own one slot.
    // Exchanging indices keeps all shared_ptr replacement on the writer side.
    std::array<std::shared_ptr<const ByteData>, 3> slots;
    unsigned writerSlot = 0;
    unsigned readerSlot = 1;
    std::atomic<unsigned> publishedSlot { 2 };
};

} // namespace bg
