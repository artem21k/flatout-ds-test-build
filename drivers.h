/* The seven rivals: name, paint, cars and character.  Edit freely - the numbers below are all there is to a driver.
   Character values run 0..100 (100 = as much as a person can have).                                              */
#pragma once
enum { MD_ROAMER, MD_MALICE, MD_NEVADA, MD_INSETTA, MD_BULLET, MD_CANYON, MD_TRUCK, MD_FLAT, MD_ROADKING, MD_SUNRAY };
enum { DR_SALLY, DR_FRANK, DR_JACK, DR_SOFIA, DR_RAY, DR_JASON, DR_KATYA, DR_COUNT };

typedef struct {
    const char *name;                    /* on the HUD */
    unsigned char col[3];                /* marker colour on the minimap / HUD */
    unsigned char car[3];                /* the cars he drives: derby, race, street (the street car when you drive a street-class car) */
    signed char   skin[3];               /* paint of those three cars (SK_*), -1 = the standard paint */
    unsigned char aggr;                  /* readiness to hit: 0 = avoids every contact, 100 = rams whenever he can */
    unsigned char avoid;                 /* care to keep clear of other cars */
    unsigned char block;                 /* closes the door on a car trying to pass */
    unsigned char revenge;               /* how hard he goes for whoever hit him last */
    unsigned char jitter;                /* unpredictable: changes line and target at random */
    unsigned char risk;                  /* late braking, speed through corners (also ramps) */
    unsigned char mistake;               /* chance of a silly slip */
    signed char   foe;                   /* the driver he hates most (goes for him first), -1 = none */
    float pace;                          /* race pace: 1.00 = normal */
    float launch;                        /* start: acceleration for the first 5 seconds */
    float stat[3][6];                    /* for each of the three cars: top speed, acceleration, handling, armour (damage taken, <1 = tougher), weight, hit force (damage dealt) */
} Driver;

static const Driver drvTab[DR_COUNT] = {
  /* Sally Taylor, 21: cheerful farm girl, no racing experience, answers rams with rams; white, red lion, 56 */
  { "S.TAYLOR", {255,120,170}, {MD_ROAMER, MD_NEVADA, MD_ROADKING}, {SK_SALLY_ROAMER, SK_SALLY_NEVADA, SK_SALLY_RK},
    10, 60, 0, 90, 20, 35, 45, -1, 0.90f, 1.00f,
    { {0.92f,0.95f,0.90f,0.75f,1.10f,1.00f},      /* derby: heavy Roamer, slow but very tough */
      {0.95f,1.00f,1.05f,1.00f,1.00f,1.00f},      /* race: lowered Nevada */
      {1.00f,1.00f,1.00f,1.00f,1.00f,1.40f} } }, /* street: Road King that hits hard */
  /* Frank Malcov, 32: a former ace, goes straight through, hardly brakes, crashes a lot; blue, 50 */
  { "F.MALCOV", {150,90,220}, {MD_ROAMER, MD_NEVADA, MD_CANYON}, {SK_FRANK_ROAMER, SK_FRANK_NEVADA, SK_FRANK_CANYON},
    85, 5, 15, 50, 30, 95, 40, DR_JACK, 1.02f, 1.30f,
    { {1.00f,1.00f,0.90f,0.80f,1.10f,2.00f},      /* derby: Roamer with double hit force */
      {1.00f,1.05f,0.95f,1.00f,1.00f,1.10f},      /* race: all-wheel Nevada */
      {1.12f,1.00f,0.90f,0.90f,1.00f,1.50f} } }, /* street: Canyon, faster, harder hitting */
  /* Jack Benton, 28: fast, aggressive, hot-tempered; yellow, 70 */
  { "J.BENTON", {255,210,30}, {MD_MALICE, MD_INSETTA, MD_SUNRAY}, {SK_JACK_MALICE, SK_JACK_INSETTA, SK_JACK_SUNRAY},
    85, 15, 20, 70, 15, 75, 10, DR_SOFIA, 1.03f, 1.00f,
    { {1.15f,1.25f,1.15f,0.70f,1.10f,1.35f},      /* derby: Malice with everything turned up */
      {1.05f,1.05f,1.05f,1.00f,1.00f,1.10f},
      {1.08f,1.08f,1.05f,1.00f,1.00f,1.20f} } },          /* street: his yellow Sunray */
  /* Sofia Martinez, 29: cool and professional, avoids contact, drives the perfect line; white-blue, 19 */
  { "S.MARTNZ", {200,205,225}, {MD_INSETTA, MD_INSETTA, MD_CANYON}, {SK_SOFIA_INSETTA, SK_SOFIA_INSETTA, SK_SOFIA_CANYON},
    8, 90, 0, 20, 5, 45, 3, -1, 1.04f, 1.00f,
    { {1.00f,1.00f,1.10f,1.35f,0.80f,0.80f},      /* derby: light, battered, weak armour */
      {1.00f,1.05f,1.15f,1.10f,0.90f,0.80f},
      {1.00f,1.00f,1.00f,0.75f,1.15f,1.00f} } }, /* street: heavy, tough Canyon */
  /* Ray Carter, 27: laid-back, does not care about the result, loves ramps; sky blue, 88 */
  { "R.CARTER", {110,190,240}, {MD_MALICE, MD_BULLET, MD_BULLET}, {SK_RAY_MALICE, SK_RAY_BULLET, SK_RAY_BULLET},
    15, 55, 0, 20, 25, 60, 25, -1, 0.88f, 1.00f,
    { {1.00f,0.75f,0.85f,1.00f,1.00f,1.00f},      /* derby: quick but slow to pick up, fussy to steer */
      {0.95f,0.95f,1.00f,1.00f,1.00f,1.00f},
      {0.90f,0.90f,0.95f,1.00f,1.00f,0.80f} } }, /* street: cut-down Bullet GT */
  /* Jason Walker, 27: hot-headed, reckless, hunts Jack; coal black with flames, 32 */
  { "J.WALKER", {70,70,80}, {MD_MALICE, MD_BULLET, MD_BULLET}, {SK_JASON_MALICE, SK_JASON_BULLET, SK_JASON_BULLET},
    90, 5, 85, 80, 20, 65, 30, DR_JACK, 1.00f, 1.00f,
    { {1.00f,1.05f,0.95f,0.85f,1.15f,1.60f},      /* derby: Malice with a stronger hit */
      {0.93f,0.95f,0.85f,1.00f,1.10f,1.20f},      /* race: a weaker Bullet GT */
      {1.00f,1.00f,0.85f,0.90f,1.05f,1.60f} } }, /* street: the real Bullet GT, hitting harder, tail happy */
  /* Katya Jackson, 34: impulsive and unpredictable, drops the race to push whoever angered her; red with dragons, 61 */
  { "K.JACKSN", {230,40,50}, {MD_MALICE, MD_INSETTA, MD_FLAT}, {SK_KATYA_MALICE, SK_KATYA_INSETTA, SK_KATYA_FLAT},
    75, 10, 10, 95, 70, 70, 35, -1, 1.00f, 1.00f,
    { {1.10f,1.15f,1.10f,1.30f,0.85f,0.90f},      /* derby: light and fast, weak armour */
      {0.85f,0.75f,0.80f,1.30f,1.00f,0.90f},      /* race: Insetta cut to a quarter of its power, fragile */
      {0.75f,1.00f,1.10f,1.30f,1.00f,0.80f} } },
};
