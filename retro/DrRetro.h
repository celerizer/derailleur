#ifndef DR_RETRO_H
#define DR_RETRO_H

#include "DrCommon.h"
#include <functional>
#include <string>
#include <type_traits>
#include <QByteArray>
#include <QList>
#include <QObject>
#include <QRetro.h>
#include <QtEndian>

class QWidget;

/// Applies a Wii Remote control layout to a port's joypad
void dr_apply_wii_control(QRetro *core, unsigned port, dr_wii_control control);

/// Applies the user's global core options to a newly constructed core
void dr_apply_global_core_options(QRetro *core, dr_core which);

/// Reapplies the global core options to every existing core
void dr_reapply_global_core_options(void);

/// Makes every Dolphin core rebuild its render target, by running a few frames
/// at a neighbouring internal resolution. Dolphin only picks up a widescreen
/// change when its render target is rebuilt.
void dr_rebuild_dolphin_render_targets(void);

class DrRetro : public QObject
{
  Q_OBJECT

public:
  DrRetro(QObject *parent = nullptr)
    : QObject(parent)
  {
  }
  ~DrRetro(void) { delete m_core; }

  QRetro *core(void) const { return m_core; }
  bool isValid(void) const { return m_valid; }

  /// Takes ownership of a core, replacing any previous one
  virtual void setCore(QRetro *core)
  {
    delete m_core;
    m_core = core;

    /* All core options are set programmatically */
    if (m_core)
      m_core->options()->setConfigAccess(QRetroOptions::NoRead);
  }

  /// Creates a core that loads with a ROM on first boot; invalid if the ROM is missing
  virtual void init(dr_core core, const QString &rom, bool saving = false);

  /// As above, with the core given by name or path, and no global core options
  void init(const QString &core, const QString &rom, bool saving = false);

  /// Core library and content paths, loaded on first boot
  std::string corePath(void) const { return m_corePath; }
  std::string gamePath(void) const { return m_gamePath; }
  void setCorePath(const std::string &path) { m_corePath = path; }
  void setGamePath(const std::string &path) { m_gamePath = path; }

  /// Loads the core library before the first content load; false on failure
  virtual bool loadCore(void);

  /// Boots the core if needed, then calls `onBooted` on the timing thread after
  /// `frames` frames; false if the core can't load
  bool boot(unsigned frames, std::function<void()> onBooted);

  /// Whether a boot countdown is in progress
  bool booting(void) const { return m_bootCountdown > 0; }

  /// Whether the core is loaded
  bool booted(void) const { return m_booted; }

  /// Unloads the core and content to free memory; GUI thread only, while not in use
  void shutdown(void);

  /// Loads a named state from the state directory; false on failure
  bool loadState(const char *name);

  /// Applies a mini-game's emulation quirks to the core's options
  virtual void applyQuirks(const dr_mp_minigame_t *minigame);

  /// A window container around the core, focusable without a click
  QWidget *createWidget(QWidget *parent);

  /// Resizes the core's window to fill its container; GUI thread only
  void resizeToContainer(void);

  virtual void pause(void)
  {
    if (m_core)
      m_core->pause();
  }
  virtual void unpause(void)
  {
    if (m_core)
      m_core->unpause();
  }
  virtual void startCore(void)
  {
    if (m_core)
      m_core->startCore();
  }

  /// Applies one Wii control layout to every port
  void applyWiiControls(dr_wii_control control);

public:
  dr_error readu8(uint8_t *out, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error reads8(int8_t *out, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error readu16(uint16_t *out, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error reads16(int16_t *out, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error readu32(uint32_t *out, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error reads32(int32_t *out, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error readu64(uint64_t *out, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error reads64(int64_t *out, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error readf32(float *out, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error readf64(double *out, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error writeu8(uint8_t val, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error writes8(int8_t val, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error writeu16(uint16_t val, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error writes16(int16_t val, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error writeu32(uint32_t val, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error writes32(int32_t val, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error writeu64(uint64_t val, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error writes64(int64_t val, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error writef32(float val, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);
  dr_error writef64(double val, size_t addr, dr_endianness endianness = DR_ENDIANNESS_INVALID);

  /**
   * Follows the pointer chain of a value to the address it finally accesses
   * @param out The resolved address
   * @param value The value whose `depth` pointers are followed from its `address`
   * @param endianness The endianness of each pointer, if different from the core's default
   */
  dr_error resolveValue(
    size_t *out, const dr_value_t &value, dr_endianness endianness = DR_ENDIANNESS_INVALID);

  /**
   * Reads a value from emulated memory into a sized buffer
   * @param out A pointer to the buffer, which should match the `dr_value_type` of `value`,
   *   ie. a `uint32_t` for `DR_VALUE_TYPE_U32`
   * @param value The value information that details where to read from
   * @param endianness The endianness, if different from the core's default
   */
  template <typename T>
  dr_error readValue(
    T *out, const dr_value_t &value, dr_endianness endianness = DR_ENDIANNESS_INVALID)
  {
    static_assert(std::is_arithmetic<T>::value, "Invalid type to read into");
    size_t address = 0;
    dr_error err = resolveValue(&address, value, endianness);

    if (err != DR_OK)
      return err;

    switch (value.type)
    {
    case DR_VALUE_TYPE_S8:
    {
      int8_t result = 0;
      err = reads8(&result, address, endianness);
      *out = static_cast<T>(result);
      break;
    }
    case DR_VALUE_TYPE_U8:
    {
      uint8_t result = 0;
      err = readu8(&result, address, endianness);
      *out = static_cast<T>(result);
      break;
    }
    case DR_VALUE_TYPE_S16:
    {
      int16_t result = 0;
      err = reads16(&result, address, endianness);
      *out = static_cast<T>(result);
      break;
    }
    case DR_VALUE_TYPE_U16:
    {
      uint16_t result = 0;
      err = readu16(&result, address, endianness);
      *out = static_cast<T>(result);
      break;
    }
    case DR_VALUE_TYPE_S32:
    {
      int32_t result = 0;
      err = reads32(&result, address, endianness);
      *out = static_cast<T>(result);
      break;
    }
    case DR_VALUE_TYPE_U32:
    case DR_VALUE_TYPE_POINTER:
    {
      uint32_t result = 0;
      err = readu32(&result, address, endianness);
      *out = static_cast<T>(result);
      break;
    }
    case DR_VALUE_TYPE_S64:
    {
      int64_t result = 0;
      err = reads64(&result, address, endianness);
      *out = static_cast<T>(result);
      break;
    }
    case DR_VALUE_TYPE_U64:
    {
      uint64_t result = 0;
      err = readu64(&result, address, endianness);
      *out = static_cast<T>(result);
      break;
    }
    case DR_VALUE_TYPE_FLOAT:
    {
      float result = 0;
      err = readf32(&result, address, endianness);
      *out = static_cast<T>(result);
      break;
    }
    case DR_VALUE_TYPE_DOUBLE:
    {
      double result = 0;
      err = readf64(&result, address, endianness);
      *out = static_cast<T>(result);
      break;
    }
    default:
      return DR_ERR_INVALID_PARAMETER;
    }
    return err;
  }

  /**
   * Writes a value into emulated memory, converting it to the size of `value`
   * @param val The value to write, which should match the `dr_value_type` of `value`,
   *   ie. a `uint32_t` for `DR_VALUE_TYPE_U32`
   * @param value The value information that details where to write to
   * @param endianness The endianness, if different from the core's default
   */
  template <typename T>
  dr_error writeValue(
    T val, const dr_value_t &value, dr_endianness endianness = DR_ENDIANNESS_INVALID)
  {
    if constexpr (std::is_enum<T>::value)
      return writeValue(static_cast<std::underlying_type_t<T>>(val), value, endianness);
    else
    {
      static_assert(std::is_arithmetic<T>::value, "Invalid type to write");
      size_t address = 0;
      dr_error err = resolveValue(&address, value, endianness);

      if (err != DR_OK)
        return err;

      switch (value.type)
      {
      case DR_VALUE_TYPE_S8:
        return writes8(static_cast<int8_t>(val), address, endianness);
      case DR_VALUE_TYPE_U8:
        return writeu8(static_cast<uint8_t>(val), address, endianness);
      case DR_VALUE_TYPE_S16:
        return writes16(static_cast<int16_t>(val), address, endianness);
      case DR_VALUE_TYPE_U16:
        return writeu16(static_cast<uint16_t>(val), address, endianness);
      case DR_VALUE_TYPE_S32:
        return writes32(static_cast<int32_t>(val), address, endianness);
      case DR_VALUE_TYPE_U32:
      case DR_VALUE_TYPE_POINTER:
        return writeu32(static_cast<uint32_t>(val), address, endianness);
      case DR_VALUE_TYPE_S64:
        return writes64(static_cast<int64_t>(val), address, endianness);
      case DR_VALUE_TYPE_U64:
        return writeu64(static_cast<uint64_t>(val), address, endianness);
      case DR_VALUE_TYPE_FLOAT:
        return writef32(static_cast<float>(val), address, endianness);
      case DR_VALUE_TYPE_DOUBLE:
        return writef64(static_cast<double>(val), address, endianness);
      default:
        return DR_ERR_INVALID_PARAMETER;
      }
    }
  }

  void log(unsigned level, const char *message);
  void writeForFrames(size_t addr, const void *value, unsigned bytes, unsigned frames,
    dr_endianness endianness = DR_ENDIANNESS_INVALID);
  void writeValueForFrames(int64_t val, const dr_value_t &value, unsigned frames,
    dr_endianness endianness = DR_ENDIANNESS_INVALID);
  void clearFrameWrites(void);
  void tickFrameWrites(void);

  QRetro *m_core = nullptr;
  bool m_valid = true;
  std::string m_corePath;
  std::string m_gamePath;
  QWidget *m_container = nullptr;

protected:
  /// Default endianness for memory access
  dr_endianness m_endianness = DR_ENDIANNESS_LITTLE;
  dr_endianness resolveEndianness(dr_endianness endianness) const
  {
    return endianness == DR_ENDIANNESS_INVALID ? m_endianness : endianness;
  }

private:
  struct FrameWrite
  {
    size_t addr;
    QByteArray data;
    dr_endianness endianness;
    unsigned frames;
  };
  QList<FrameWrite> m_frameWrites;

  void setPaths(const QString &corePath, const QString &rom);

  bool m_booted = false;
  bool m_bootHookInstalled = false;
  int m_bootCountdown = 0;
  std::function<void()> m_onBooted;

signals:
  void logMessage(unsigned level, const QString &message);
};

#endif
