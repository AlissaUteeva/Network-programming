#pragma once

// Заявка в техподдержку и ее сериализация / десериализация.
//
// Формат пакета по сети (все числа в big-endian, т.е. сетевом порядке байт):
//
//   [uint32 длина_полезной_нагрузки]           - заголовок, чтобы сервер знал, сколько читать
//   [uint32 длина_имени][байты имени]           - имя заявителя
//   [uint32 длина_описания][байты описания]     - описание проблемы
//   [uint8  приоритет]                          - 0..3 (Low, Medium, High, Critical)
//   [uint64 биты double]                        - время решения в часах (IEEE-754)
//
// Порядок байт делаем вручную сдвигами, поэтому код одинаково работает
// на любой платформе и не зависит от htonl/ntohl.

#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

enum class Priority : std::uint8_t
{
    Low = 0,
    Medium = 1,
    High = 2,
    Critical = 3
};

inline std::string toString(Priority p)
{
    switch (p)
    {
    case Priority::Low:    return "Low";
    case Priority::Medium: return "Medium";
    case Priority::High:   return "High";
    default:               return "Critical";
    }
}

struct Ticket
{
    std::string name;        // Имя заявителя
    std::string description; // Описание проблемы
    Priority priority = Priority::Low;
    double hours = 0.0;      // Время решения в часах
};

// ---------------------------------------------------------------------------
// Запись примитивов в буфер
// ---------------------------------------------------------------------------

inline void writeU8(std::vector<char>& buf, std::uint8_t v)
{
    buf.push_back(static_cast<char>(v));
}

inline void writeU32(std::vector<char>& buf, std::uint32_t v)
{
    for (int shift = 24; shift >= 0; shift -= 8)
        buf.push_back(static_cast<char>((v >> shift) & 0xFF));
}

inline void writeU64(std::vector<char>& buf, std::uint64_t v)
{
    for (int shift = 56; shift >= 0; shift -= 8)
        buf.push_back(static_cast<char>((v >> shift) & 0xFF));
}

inline void writeDouble(std::vector<char>& buf, double v)
{
    std::uint64_t bits = 0;
    std::memcpy(&bits, &v, sizeof(bits)); // Берем "сырые" биты double
    writeU64(buf, bits);
}

inline void writeString(std::vector<char>& buf, const std::string& s)
{
    writeU32(buf, static_cast<std::uint32_t>(s.size()));
    buf.insert(buf.end(), s.begin(), s.end());
}

// ---------------------------------------------------------------------------
// Чтение примитивов из буфера (с проверкой границ)
// ---------------------------------------------------------------------------

class Reader
{
public:
    explicit Reader(const std::vector<char>& data) : buf(data) {}

    bool readU8(std::uint8_t& out)
    {
        if (!has(1)) return false;
        out = byte(pos++);
        return true;
    }

    bool readU32(std::uint32_t& out)
    {
        if (!has(4)) return false;
        out = 0;
        for (int i = 0; i < 4; ++i) out = (out << 8) | byte(pos++);
        return true;
    }

    bool readU64(std::uint64_t& out)
    {
        if (!has(8)) return false;
        out = 0;
        for (int i = 0; i < 8; ++i) out = (out << 8) | byte(pos++);
        return true;
    }

    bool readDouble(double& out)
    {
        std::uint64_t bits = 0;
        if (!readU64(bits)) return false;
        std::memcpy(&out, &bits, sizeof(out));
        return true;
    }

    bool readString(std::string& out)
    {
        std::uint32_t len = 0;
        if (!readU32(len) || !has(len)) return false;
        out.assign(buf.begin() + static_cast<std::ptrdiff_t>(pos),
                   buf.begin() + static_cast<std::ptrdiff_t>(pos + len));
        pos += len;
        return true;
    }

    bool atEnd() const { return pos == buf.size(); }

private:
    bool has(std::size_t n) const { return buf.size() - pos >= n; }
    std::uint8_t byte(std::size_t i) const { return static_cast<std::uint8_t>(buf[i]); }

    const std::vector<char>& buf;
    std::size_t pos = 0;
};

// ---------------------------------------------------------------------------
// Сериализация / десериализация заявки
// ---------------------------------------------------------------------------

// Заявка -> полезная нагрузка (без заголовка длины)
inline std::vector<char> serialize(const Ticket& t)
{
    std::vector<char> buf;
    writeString(buf, t.name);
    writeString(buf, t.description);
    writeU8(buf, static_cast<std::uint8_t>(t.priority));
    writeDouble(buf, t.hours);
    return buf;
}

// Заявка -> готовый пакет для отправки (заголовок длины + нагрузка)
inline std::vector<char> makePacket(const Ticket& t)
{
    std::vector<char> payload = serialize(t);
    std::vector<char> packet;
    writeU32(packet, static_cast<std::uint32_t>(payload.size()));
    packet.insert(packet.end(), payload.begin(), payload.end());
    return packet;
}

// Полезная нагрузка -> заявка. Если данные битые, возвращаем nullopt
inline std::optional<Ticket> deserialize(const std::vector<char>& data)
{
    Reader r(data);
    Ticket t;
    std::uint8_t prio = 0;

    if (!r.readString(t.name))        return std::nullopt;
    if (!r.readString(t.description)) return std::nullopt;
    if (!r.readU8(prio) || prio > 3)  return std::nullopt;
    if (!r.readDouble(t.hours))       return std::nullopt;
    if (!r.atEnd())                   return std::nullopt;

    t.priority = static_cast<Priority>(prio);
    return t;
}
