// Auto-generated Edge AI Model untuk ESP32 + Sensor MAX30102
// Kelas: 0=Normal, 1=Mild-Arrhythmia, 2=Hypoxia-Warning, 3=Critical-Alert
#ifndef EDGE_TRIASE_MODEL_H
#define EDGE_TRIASE_MODEL_H

inline int predict_triase(float bpm, float spo2) {
  // Guard: Invalid or no-finger reading
  if (bpm <= 0.0f || spo2 <= 0.0f) return 0;

  if (spo2 <= 94.4550f) {
    if (spo2 <= 88.6600f) {
      if (spo2 <= 87.9350f) {
        return 3; // Critical-Alert
      } else {
        if (bpm <= 51.7250f) {
          return 3; // Critical-Alert
        } else {
          if (bpm <= 134.6200f) {
            return 2; // Hypoxia-Warning
          } else {
            return 3; // Critical-Alert
          }
        }
      }
    } else {
      if (bpm <= 135.8950f) {
        if (bpm <= 60.6000f) {
          if (bpm <= 44.0200f) {
            return 3; // Critical-Alert
          } else {
            return 1; // Mild-Arrhythmia
          }
        } else {
          if (bpm <= 130.4300f) {
            if (spo2 <= 93.9950f) {
              return 2; // Hypoxia-Warning
            } else {
              if (bpm <= 100.4100f) {
                return 2; // Hypoxia-Warning
              } else {
                if (spo2 <= 94.3050f) {
                  if (bpm <= 109.7250f) {
                    return 1; // Mild-Arrhythmia
                  } else {
                    if (bpm <= 114.9000f) {
                      return 2; // Hypoxia-Warning
                    } else {
                      return 1; // Mild-Arrhythmia
                    }
                  }
                } else {
                  if (spo2 <= 94.4100f) {
                    if (spo2 <= 94.3950f) {
                      return 2; // Hypoxia-Warning
                    } else {
                      return 2; // Hypoxia-Warning
                    }
                  } else {
                    return 1; // Mild-Arrhythmia
                  }
                }
              }
            }
          } else {
            return 1; // Mild-Arrhythmia
          }
        }
      } else {
        return 3; // Critical-Alert
      }
    }
  } else {
    if (bpm <= 59.7500f) {
      if (bpm <= 43.7500f) {
        return 3; // Critical-Alert
      } else {
        return 1; // Mild-Arrhythmia
      }
    } else {
      if (bpm <= 100.2500f) {
        return 0; // Normal
      } else {
        if (bpm <= 135.9650f) {
          return 1; // Mild-Arrhythmia
        } else {
          return 3; // Critical-Alert
        }
      }
    }
  }
}

inline const char* get_triase_label(int kode) {
  switch(kode) {
    case 0: return "Normal";
    case 1: return "Mild-Arrhythmia";
    case 2: return "Hypoxia-Warning";
    case 3: return "Critical-Alert";
    default: return "Unknown";
  }
}
#endif