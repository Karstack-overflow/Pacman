#pragma once

#include <QByteArray>

#include <array>

// Kurze, beim Start berechnete Töne. Abgespielt werden sie nur unter Windows, sonst bleibt das Spiel stumm.
class Ton {
public:
    enum class Klang { Start, Punkt, Geisterpunkt, Geist, Frucht, ExtraLeben, Tod, LevelGeschafft, Anzahl };

    Ton();
    ~Ton();
    Ton(const Ton&) = delete;
    Ton& operator=(const Ton&) = delete;

    void spielen(Klang klang);
    bool istAn() const { return m_an; }
    void setzeAn(bool an);

private:
    void stoppen();

    std::array<QByteArray, std::size_t(Klang::Anzahl)> m_klaenge;    // fertige WAV-Dateien im Speicher
    bool m_an = true;
};
