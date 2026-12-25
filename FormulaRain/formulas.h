// Die Formeln, die über den Bildschirm laufen. Zeilen ändern, löschen oder ergänzen – fertig.
//
// Schreibweise:
//   ein Zeichen = ein Feld in der Spalte, geschrieben wird hier ganz normal von links nach rechts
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

enum Field : uint8_t { BASICS, NETWORKS, FIELDS, AC, FIELD_COUNT };

struct Formula {
  Field       field;
  const char* text;
  const char* de;   // Name (Formel des Augenblicks, Webseite)
  const char* en;
  const char* textEn;   // englische Schreibweise (V statt U, …), weglassen = wie text

  const char* textFor(bool english) const { return english && textEn ? textEn : text; }
};

static const Formula FORMULAS[] = {
  // Grundlagen
  {BASICS, "U=R·I",               "Ohmsches Gesetz", "Ohm's law", "V=R·I"},
  {BASICS, "I=U/R",               "Ohmsches Gesetz, Strom", "Ohm's law, current", "I=V/R"},
  {BASICS, "R=U/I",               "Ohmsches Gesetz, Widerstand", "Ohm's law, resistance", "R=V/I"},
  {BASICS, "P=U·I",               "Elektrische Leistung", "Electric power", "P=V·I"},
  {BASICS, "P=I²·R",              "Leistung aus Strom und Widerstand", "Power from current and resistance"},
  {BASICS, "P=U²/R",              "Leistung aus Spannung und Widerstand", "Power from voltage and resistance", "P=V²/R"},
  {BASICS, "W=P·t",               "Elektrische Arbeit", "Electric energy"},
  {BASICS, "Q=I·t",               "Elektrische Ladung", "Electric charge"},
  {BASICS, "G=1/R",               "Leitwert", "Conductance"},
  {BASICS, "J=I/A",               "Stromdichte", "Current density"},
  {BASICS, "R=ρ·l/A",             "Leiterwiderstand", "Resistance of a conductor"},
  {BASICS, "R=R_{20}·(1+α·ΔT)",   "Widerstand bei Erwärmung", "Resistance versus temperature"},
  {BASICS, "η=P_{ab}/P_{zu}",     "Wirkungsgrad", "Efficiency", "η=P_{out}/P_{in}"},
  {BASICS, "I=Q/t",              "Stromstärke", "Current"},
  {BASICS, "U=W/Q",              "Spannung als Arbeit je Ladung", "Voltage as work per charge", "V=W/Q"},
  {BASICS, "I=P/U",              "Strom aus der Leistung", "Current from power", "I=P/V"},
  {BASICS, "R=U²/P",             "Widerstand aus der Leistung", "Resistance from power", "R=V²/P"},
  {BASICS, "I=√(P/R)",           "Zulässiger Strom eines Widerstands", "Permissible current of a resistor"},
  {BASICS, "U=√(P·R)",           "Zulässige Spannung eines Widerstands", "Permissible voltage of a resistor", "V=√(P·R)"},
  {BASICS, "P=W/t",              "Leistung als Arbeit je Zeit", "Power as energy per time"},
  {BASICS, "W=U·I·t",            "Arbeit aus Spannung und Strom", "Energy from voltage and current", "W=V·I·t"},
  {BASICS, "W=I²·R·t",           "Stromwärme (Joule)", "Joule heating"},
  {BASICS, "P_V=I²·R",           "Leitungsverluste", "Line losses", "P_L=I²·R"},
  {BASICS, "G=κ·A/l",            "Leitwert eines Leiters", "Conductance of a conductor", "G=σ·A/l"},
  {BASICS, "J=κ·E",              "Ohmsches Gesetz im Leiter", "Ohm's law inside a conductor", "J=σ·E"},
  {BASICS, "ΔR=α·R·ΔT",          "Widerstandsänderung bei Erwärmung", "Change of resistance with temperature"},
  // Netzwerke
  {NETWORKS, "ΣI=0",              "Knotenregel (Kirchhoff)", "Kirchhoff's current law"},
  {NETWORKS, "ΣU=0",              "Maschenregel (Kirchhoff)", "Kirchhoff's voltage law", "ΣV=0"},
  {NETWORKS, "R=R_1+R_2",         "Reihenschaltung", "Resistors in series"},
  {NETWORKS, "1/R=1/R_1+1/R_2",   "Parallelschaltung", "Resistors in parallel"},
  {NETWORKS, "U_1/U_2=R_1/R_2",   "Spannungsteiler", "Voltage divider", "V_1/V_2=R_1/R_2"},
  {NETWORKS, "I_1/I_2=R_2/R_1",   "Stromteiler", "Current divider"},
  {NETWORKS, "U=U_0-R_i·I",       "Klemmenspannung einer realen Quelle", "Terminal voltage of a real source", "V=V_0-R_i·I"},
  {NETWORKS, "R_i=R_L",           "Leistungsanpassung", "Maximum power transfer"},
  {NETWORKS, "U=U_1+U_2",          "Spannungen in der Reihenschaltung", "Voltages in series", "V=V_1+V_2"},
  {NETWORKS, "I=I_1+I_2",          "Ströme in der Parallelschaltung", "Currents in parallel"},
  {NETWORKS, "G=G_1+G_2",          "Leitwerte parallel", "Conductances in parallel"},
  {NETWORKS, "R=R_1/n",            "Gleiche Widerstände parallel", "Equal resistors in parallel"},
  {NETWORKS, "R=R_1R_2/(R_1+R_2)", "Zwei Widerstände parallel", "Two resistors in parallel"},
  {NETWORKS, "C=C_1+C_2",          "Kondensatoren parallel", "Capacitors in parallel"},
  {NETWORKS, "1/C=1/C_1+1/C_2",    "Kondensatoren in Reihe", "Capacitors in series"},
  {NETWORKS, "L=L_1+L_2",          "Spulen in Reihe", "Inductors in series"},
  {NETWORKS, "I_K=U_0/R_i",        "Kurzschlussstrom", "Short-circuit current", "I_{sc}=V_0/R_i"},
  {NETWORKS, "R_i=ΔU/ΔI",          "Innenwiderstand", "Internal resistance", "R_i=ΔV/ΔI"},
  {NETWORKS, "I=U_0/(R_i+R_L)",    "Strom im belasteten Kreis", "Current in a loaded circuit", "I=V_0/(R_i+R_L)"},
  {NETWORKS, "P_{max}=U_0²/(4R_i)", "Maximale Leistung einer Quelle", "Maximum power of a source", "P_{max}=V_0²/(4R_i)"},
  {NETWORKS, "R_V=(U-U_L)/I",      "Vorwiderstand", "Series resistor", "R_S=(V-V_L)/I"},
  {NETWORKS, "R_1/R_2=R_3/R_4",    "Abgeglichene Messbrücke", "Balanced Wheatstone bridge"},
  // Felder
  {FIELDS, "C=Q/U",               "Kapazität", "Capacitance", "C=Q/V"},
  {FIELDS, "C=ε·A/d",             "Plattenkondensator", "Parallel-plate capacitor"},
  {FIELDS, "W=½·C·U²",            "Energie im Kondensator", "Energy in a capacitor", "W=½·C·V²"},
  {FIELDS, "W=½·L·I²",            "Energie in der Spule", "Energy in an inductor"},
  {FIELDS, "i=C·du/dt",           "Strom am Kondensator", "Capacitor current", "i=C·dv/dt"},
  {FIELDS, "u=L·di/dt",           "Spannung an der Spule", "Inductor voltage", "v=L·di/dt"},
  {FIELDS, "E=U/d",               "Elektrische Feldstärke", "Electric field strength", "E=V/d"},
  {FIELDS, "F=Q·E",               "Kraft im elektrischen Feld", "Force in an electric field"},
  {FIELDS, "F=k·Q_1·Q_2/r²",      "Coulombsches Gesetz", "Coulomb's law"},
  {FIELDS, "F=B·I·l",             "Lorentzkraft auf einen Leiter", "Force on a conductor"},
  {FIELDS, "Φ=B·A",               "Magnetischer Fluss", "Magnetic flux"},
  {FIELDS, "B=μ·H",               "Magnetische Flussdichte", "Magnetic flux density"},
  {FIELDS, "Θ=N·I",               "Durchflutung", "Magnetomotive force", "F_m=N·I"},
  {FIELDS, "L=N²/R_m",            "Induktivität einer Spule", "Inductance of a coil"},
  {FIELDS, "u=-N·dΦ/dt",          "Induktionsgesetz", "Faraday's law of induction", "v=-N·dΦ/dt"},
  {FIELDS, "rotE=-∂B/∂t",         "Maxwell: Induktionsgesetz", "Maxwell: Faraday's law", "curlE=-∂B/∂t"},
  {FIELDS, "rotH=J+∂D/∂t",        "Maxwell: Durchflutungsgesetz", "Maxwell: Ampère's law", "curlH=J+∂D/∂t"},
  {FIELDS, "divD=ρ",              "Maxwell: Gaußsches Gesetz", "Maxwell: Gauss's law"},
  {FIELDS, "divB=0",              "Maxwell: keine magnetischen Monopole", "Maxwell: no magnetic monopoles"},
  {FIELDS, "Q=C·U",                "Ladung eines Kondensators", "Charge of a capacitor", "Q=C·V"},
  {FIELDS, "E=F/Q",                "Feldstärke als Kraft je Ladung", "Field strength as force per charge"},
  {FIELDS, "E=Q/(4πεr²)",          "Feld einer Punktladung", "Field of a point charge"},
  {FIELDS, "φ=W/Q",                "Elektrisches Potential", "Electric potential"},
  {FIELDS, "D=ε·E",                "Elektrische Flussdichte", "Electric flux density"},
  {FIELDS, "ε=ε_0·ε_r",            "Permittivität", "Permittivity"},
  {FIELDS, "μ=μ_0·μ_r",            "Permeabilität", "Permeability"},
  {FIELDS, "H=N·I/l",              "Magnetische Feldstärke", "Magnetic field strength"},
  {FIELDS, "B=Φ/A",                "Flussdichte aus dem Fluss", "Flux density from the flux"},
  {FIELDS, "B=μ·I/(2πr)",          "Feld eines geraden Leiters", "Field of a straight wire"},
  {FIELDS, "R_m=l/(μ·A)",          "Magnetischer Widerstand", "Reluctance"},
  {FIELDS, "Φ=Θ/R_m",              "Ohmsches Gesetz des Magnetkreises", "Ohm's law of the magnetic circuit", "Φ=F_m/R_m"},
  {FIELDS, "Ψ=N·Φ",                "Verketteter Fluss", "Flux linkage"},
  {FIELDS, "L=Ψ/I",                "Induktivität aus dem Fluss", "Inductance from the flux linkage"},
  {FIELDS, "u=B·l·v",              "Induktion im bewegten Leiter", "Induction in a moving conductor", "e=B·l·v"},
  {FIELDS, "F=Q·v·B",              "Lorentzkraft auf eine Ladung", "Lorentz force on a charge"},
  {FIELDS, "F=B²·A/(2μ)",          "Haltekraft eines Magneten", "Holding force of a magnet"},
  {FIELDS, "w=½·ε·E²",             "Energiedichte im elektrischen Feld", "Energy density of the electric field"},
  {FIELDS, "c=1/√(μ·ε)",           "Lichtgeschwindigkeit", "Speed of light"},
  {FIELDS, "S=E×H",                "Poynting-Vektor", "Poynting vector"},
  // Wechselstrom
  {AC, "f=1/T",                   "Frequenz", "Frequency"},
  {AC, "ω=2·π·f",                 "Kreisfrequenz", "Angular frequency"},
  {AC, "λ=c/f",                   "Wellenlänge", "Wavelength"},
  {AC, "u=û·sin(ω·t)",            "Sinusförmige Spannung", "Sinusoidal voltage", "v=V_p·sin(ω·t)"},
  {AC, "U=û/√2",                  "Effektivwert (Sinus)", "RMS value (sine)", "V=V_p/√2"},
  {AC, "X_L=ω·L",                 "Induktiver Blindwiderstand", "Inductive reactance"},
  {AC, "X_C=1/(ω·C)",             "Kapazitiver Blindwiderstand", "Capacitive reactance"},
  {AC, "Z=R+jX",                  "Komplexe Impedanz", "Complex impedance"},
  {AC, "Z=√(R²+X²)",              "Scheinwiderstand", "Magnitude of the impedance"},
  {AC, "tanφ=X/R",                "Phasenwinkel", "Phase angle"},
  {AC, "S=U·I",                   "Scheinleistung", "Apparent power", "S=V·I"},
  {AC, "P=U·I·cosφ",              "Wirkleistung", "Active power", "P=V·I·cosφ"},
  {AC, "Q=U·I·sinφ",              "Blindleistung", "Reactive power", "Q=V·I·sinφ"},
  {AC, "S²=P²+Q²",                "Leistungsdreieck", "Power triangle"},
  {AC, "P=√3·U·I·cosφ",           "Drehstromleistung", "Three-phase power", "P=√3·V·I·cosφ"},
  {AC, "U_1/U_2=N_1/N_2",         "Idealer Transformator", "Ideal transformer", "V_1/V_2=N_1/N_2"},
  {AC, "τ=R·C",                   "Zeitkonstante RC-Glied", "RC time constant"},
  {AC, "τ=L/R",                   "Zeitkonstante RL-Glied", "RL time constant"},
  {AC, "f_g=1/(2πRC)",            "Grenzfrequenz RC-Glied", "RC cut-off frequency", "f_c=1/(2πRC)"},
  {AC, "f_0=1/(2π√(LC))",         "Resonanzfrequenz", "Resonant frequency"},
  {AC, "T=1/f",                    "Periodendauer", "Period"},
  {AC, "Z=U/I",                    "Scheinwiderstand aus Spannung und Strom", "Impedance from voltage and current", "Z=V/I"},
  {AC, "Y=1/Z",                    "Scheinleitwert", "Admittance"},
  {AC, "X=X_L-X_C",                "Blindwiderstand der Reihenschaltung", "Reactance of a series circuit"},
  {AC, "I=î/√2",                   "Effektivwert des Stroms", "RMS current", "I=I_p/√2"},
  {AC, "i=î·sin(ω·t)",             "Sinusförmiger Strom", "Sinusoidal current", "i=I_p·sin(ω·t)"},
  {AC, "cosφ=P/S",                 "Leistungsfaktor", "Power factor"},
  {AC, "S=√(P²+Q²)",               "Scheinleistung aus P und Q", "Apparent power from P and Q"},
  {AC, "Q=I²·X",                   "Blindleistung am Blindwiderstand", "Reactive power of a reactance"},
  {AC, "S=√3·U·I",                 "Scheinleistung bei Drehstrom", "Three-phase apparent power", "S=√3·V·I"},
  {AC, "Q=√3·U·I·sinφ",            "Blindleistung bei Drehstrom", "Three-phase reactive power", "Q=√3·V·I·sinφ"},
  {AC, "U=√3·U_{Str}",             "Leiterspannung im Stern", "Line voltage, star connection", "V=√3·V_{ph}"},
  {AC, "I=√3·I_{Str}",             "Leiterstrom im Dreieck", "Line current, delta connection", "I=√3·I_{ph}"},
  {AC, "I_1/I_2=N_2/N_1",          "Ströme am Transformator", "Transformer currents"},
  {AC, "f_g=R/(2πL)",              "Grenzfrequenz RL-Glied", "RL cut-off frequency", "f_c=R/(2πL)"},
  {AC, "ω_0=1/√(LC)",              "Resonanz-Kreisfrequenz", "Resonant angular frequency"},
  {AC, "B=f_0/Q",                  "Bandbreite eines Schwingkreises", "Bandwidth of a resonant circuit"},
};
static constexpr int FORMULA_COUNT = sizeof(FORMULAS) / sizeof(FORMULAS[0]);
