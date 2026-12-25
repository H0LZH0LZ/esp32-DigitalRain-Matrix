// Die Formeln, die über den Bildschirm laufen. Zeilen ändern, löschen oder ergänzen – fertig.
//
// Schreibweise:
//   ein Zeichen = ein Feld in der Spalte, gelesen wird von oben nach unten
//   ² ³        kleine Hochzahl am Zeichen davor
//   ^2         beliebiges hochgestelltes Zeichen
//   _1         ein tiefgestelltes Zeichen, steht am Zeichen davor
//   _{ges}     zwei oder drei tiefgestellte Zeichen, bekommen ein eigenes Feld
//
// Es dürfen höchstens 16 Felder sein (Hochformat). Im Querformat passen 8 Felder, dort
// werden nur die kürzeren Formeln gezeigt. Neue Sonderzeichen braucht die Schrift:
// danach tools/make_font.py laufen lassen. tests/run.sh prüft beides.
#pragma once
#include <stdint.h>

enum Field : uint8_t { BASICS, NETWORKS, FIELDS, AC, ELECTRONICS, DIGITAL, FIELD_COUNT };

struct Formula {
  Field       field;
  const char* text;
  const char* de;   // Name (nur für die Webseite)
  const char* en;
};

static const Formula FORMULAS[] = {
  // Grundlagen
  {BASICS, "U=R·I",               "Ohmsches Gesetz", "Ohm's law"},
  {BASICS, "I=U/R",               "Ohmsches Gesetz, Strom", "Ohm's law, current"},
  {BASICS, "R=U/I",               "Ohmsches Gesetz, Widerstand", "Ohm's law, resistance"},
  {BASICS, "P=U·I",               "Elektrische Leistung", "Electric power"},
  {BASICS, "P=I²·R",              "Leistung aus Strom und Widerstand", "Power from current and resistance"},
  {BASICS, "P=U²/R",              "Leistung aus Spannung und Widerstand", "Power from voltage and resistance"},
  {BASICS, "W=P·t",               "Elektrische Arbeit", "Electric energy"},
  {BASICS, "Q=I·t",               "Elektrische Ladung", "Electric charge"},
  {BASICS, "G=1/R",               "Leitwert", "Conductance"},
  {BASICS, "J=I/A",               "Stromdichte", "Current density"},
  {BASICS, "R=ρ·l/A",             "Leiterwiderstand", "Resistance of a conductor"},
  {BASICS, "R=R_{20}·(1+α·ΔT)",   "Widerstand bei Erwärmung", "Resistance versus temperature"},
  {BASICS, "η=P_{ab}/P_{zu}",     "Wirkungsgrad", "Efficiency"},
  // Netzwerke
  {NETWORKS, "ΣI=0",              "Knotenregel (Kirchhoff)", "Kirchhoff's current law"},
  {NETWORKS, "ΣU=0",              "Maschenregel (Kirchhoff)", "Kirchhoff's voltage law"},
  {NETWORKS, "R=R_1+R_2",         "Reihenschaltung", "Resistors in series"},
  {NETWORKS, "1/R=1/R_1+1/R_2",   "Parallelschaltung", "Resistors in parallel"},
  {NETWORKS, "U_1/U_2=R_1/R_2",   "Spannungsteiler", "Voltage divider"},
  {NETWORKS, "I_1/I_2=R_2/R_1",   "Stromteiler", "Current divider"},
  {NETWORKS, "U=U_0-R_i·I",       "Klemmenspannung einer realen Quelle", "Terminal voltage of a real source"},
  {NETWORKS, "R_i=R_L",           "Leistungsanpassung", "Maximum power transfer"},
  // Felder
  {FIELDS, "C=Q/U",               "Kapazität", "Capacitance"},
  {FIELDS, "C=ε·A/d",             "Plattenkondensator", "Parallel-plate capacitor"},
  {FIELDS, "W=½·C·U²",            "Energie im Kondensator", "Energy in a capacitor"},
  {FIELDS, "W=½·L·I²",            "Energie in der Spule", "Energy in an inductor"},
  {FIELDS, "i=C·du/dt",           "Strom am Kondensator", "Capacitor current"},
  {FIELDS, "u=L·di/dt",           "Spannung an der Spule", "Inductor voltage"},
  {FIELDS, "E=U/d",               "Elektrische Feldstärke", "Electric field strength"},
  {FIELDS, "F=Q·E",               "Kraft im elektrischen Feld", "Force in an electric field"},
  {FIELDS, "F=k·Q_1·Q_2/r²",      "Coulombsches Gesetz", "Coulomb's law"},
  {FIELDS, "F=B·I·l",             "Lorentzkraft auf einen Leiter", "Force on a conductor"},
  {FIELDS, "Φ=B·A",               "Magnetischer Fluss", "Magnetic flux"},
  {FIELDS, "B=μ·H",               "Magnetische Flussdichte", "Magnetic flux density"},
  {FIELDS, "Θ=N·I",               "Durchflutung", "Magnetomotive force"},
  {FIELDS, "L=N²/R_m",            "Induktivität einer Spule", "Inductance of a coil"},
  {FIELDS, "u=-N·dΦ/dt",          "Induktionsgesetz", "Faraday's law of induction"},
  {FIELDS, "rotE=-∂B/∂t",         "Maxwell: Induktionsgesetz", "Maxwell: Faraday's law"},
  {FIELDS, "rotH=J+∂D/∂t",        "Maxwell: Durchflutungsgesetz", "Maxwell: Ampère's law"},
  {FIELDS, "divD=ρ",              "Maxwell: Gaußsches Gesetz", "Maxwell: Gauss's law"},
  {FIELDS, "divB=0",              "Maxwell: keine magnetischen Monopole", "Maxwell: no magnetic monopoles"},
  // Wechselstrom
  {AC, "f=1/T",                   "Frequenz", "Frequency"},
  {AC, "ω=2·π·f",                 "Kreisfrequenz", "Angular frequency"},
  {AC, "λ=c/f",                   "Wellenlänge", "Wavelength"},
  {AC, "u=û·sin(ω·t)",            "Sinusförmige Spannung", "Sinusoidal voltage"},
  {AC, "U=û/√2",                  "Effektivwert (Sinus)", "RMS value (sine)"},
  {AC, "X_L=ω·L",                 "Induktiver Blindwiderstand", "Inductive reactance"},
  {AC, "X_C=1/(ω·C)",             "Kapazitiver Blindwiderstand", "Capacitive reactance"},
  {AC, "Z=R+jX",                  "Komplexe Impedanz", "Complex impedance"},
  {AC, "Z=√(R²+X²)",              "Scheinwiderstand", "Magnitude of the impedance"},
  {AC, "tanφ=X/R",                "Phasenwinkel", "Phase angle"},
  {AC, "S=U·I",                   "Scheinleistung", "Apparent power"},
  {AC, "P=U·I·cosφ",              "Wirkleistung", "Active power"},
  {AC, "Q=U·I·sinφ",              "Blindleistung", "Reactive power"},
  {AC, "S²=P²+Q²",                "Leistungsdreieck", "Power triangle"},
  {AC, "P=√3·U·I·cosφ",           "Drehstromleistung", "Three-phase power"},
  {AC, "U_1/U_2=N_1/N_2",         "Idealer Transformator", "Ideal transformer"},
  {AC, "τ=R·C",                   "Zeitkonstante RC-Glied", "RC time constant"},
  {AC, "τ=L/R",                   "Zeitkonstante RL-Glied", "RL time constant"},
  {AC, "f_g=1/(2πRC)",            "Grenzfrequenz RC-Glied", "RC cut-off frequency"},
  {AC, "f_0=1/(2π√(LC))",         "Resonanzfrequenz", "Resonant frequency"},
  // Elektronik
  {ELECTRONICS, "R=(U-U_F)/I",    "LED-Vorwiderstand", "LED series resistor"},
  {ELECTRONICS, "I_C=B·I_B",      "Stromverstärkung des Transistors", "Transistor current gain"},
  {ELECTRONICS, "I_E=I_B+I_C",    "Emitterstrom", "Emitter current"},
  {ELECTRONICS, "U_T=k·T/q",      "Temperaturspannung", "Thermal voltage"},
  {ELECTRONICS, "V=-R_2/R_1",     "Invertierender Verstärker", "Inverting amplifier"},
  {ELECTRONICS, "V=1+R_2/R_1",    "Nichtinvertierender Verstärker", "Non-inverting amplifier"},
  {ELECTRONICS, "G=20·lg(U_2/U_1)", "Spannungsverstärkung in dB", "Voltage gain in dB"},
  // Digitaltechnik
  {DIGITAL, "¬(A∧B)=¬A∨¬B",       "De Morgan, NAND", "De Morgan, NAND"},
  {DIGITAL, "¬(A∨B)=¬A∧¬B",       "De Morgan, NOR", "De Morgan, NOR"},
  {DIGITAL, "S=A⊕B",              "Halbaddierer, Summe", "Half adder, sum"},
  {DIGITAL, "C=A∧B",              "Halbaddierer, Übertrag", "Half adder, carry"},
  {DIGITAL, "f_s>2·f_{max}",      "Abtasttheorem", "Sampling theorem"},
  {DIGITAL, "U_{LSB}=U_{ref}/2^N", "Auflösung eines ADC", "ADC resolution"},
  {DIGITAL, "P=α·C·U²·f",         "Verlustleistung von CMOS-Logik", "CMOS switching power"},
};
static constexpr int FORMULA_COUNT = sizeof(FORMULAS) / sizeof(FORMULAS[0]);
