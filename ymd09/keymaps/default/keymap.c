/*
Copyright 2023
This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 2 of the License, or
(at your option) any later version.
...
*/

#include QMK_KEYBOARD_H
#include "deferred_exec.h"   // <-- нужно для работы отложенного джиттера

enum custom_keycodes {
    KC_JIGGLER = SAFE_RANGE,
    RGB_CYCLE   // клавиша переключения подсветки
};

static deferred_token jiggle_token = INVALID_DEFERRED_TOKEN;
static bool jiggler_active = false; // флаг состояния джиттера

// Состояние подсветки: 0 = выключено, 1 = статичный градиент, 2 = радуга (Rainbow Mood)
static uint8_t rgb_state = 1; // после прошивки по умолчанию включен градиент

// Функция, вызываемая по таймеру (раз в 5 минут)
static uint32_t jiggle_callback(uint32_t trigger_time, void *cb_arg) {
    tap_code16(KC_F24);  // Нажимаем "пустую" клавишу F24 (не влияет на работу)
    return 300000;       // Снова вызвать через 300 000 мс = 5 минут
}

// Обработка нажатий наших кастомных клавиш
bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    // Джиттлер
    if (keycode == KC_JIGGLER && record->event.pressed) {
        if (jiggler_active) { 
            cancel_deferred_exec(jiggle_token); // Останавливаем джиттер
            jiggle_token = INVALID_DEFERRED_TOKEN;
            jiggler_active = false;
        } else {
            jiggle_token = defer_exec(300000, jiggle_callback, NULL); // Запускаем джиттер (первое срабатывание через 5 минут)
            jiggler_active = true;
        }
        return false; // Не пропускаем нажатие дальше
    }

    // Переключение подсветки
    if (keycode == RGB_CYCLE && record->event.pressed) {
        rgb_state = (rgb_state + 1) % 3; // цикл 0 -> 1 -> 2 -> 0

        switch (rgb_state) {
            case 0: // Выключено
                rgb_matrix_disable_noeeprom();
                break;
            case 1: // Статичный градиент
                rgb_matrix_enable_noeeprom();
                rgb_matrix_mode(RGB_MATRIX_STATIC_GRADIENT);
                break;
            case 2: // Радуга (Rainbow Mood)
                rgb_matrix_enable_noeeprom();
                rgb_matrix_mode(RGB_MATRIX_RAINBOW_MOOD);
                break;
        }
        return false;
    }

    return true;
}

// Индикатор на RGB-подсветке: когда джиттер активен, первая клавиша горит зелёным
bool rgb_matrix_indicators_user(void) {
    if (jiggler_active) {
        // Устанавливаем цвет светодиода [0,0] (матрица 0,0 — это верхняя правая клавиша "9")
        rgb_matrix_set_color(0, 0, 0, 127, 0); // Зеленый (R=0, G=127, B=0)
    }
    return false; // Разрешаем стандартному эффекту управлять остальными светодиодами
}

// Основная раскладка
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {

  /*
   * Слой 0: Цифры
   * ┌───┬───┬───┐
   * │ 7 │ 8 │ 9 │
   * ├───┼───┼───┤
   * │ 4 │ 5 │ 6 │
   * ├───┼───┼───┤
   * │ 1 │ 2 │ 3 │
   * └───┴───┴───┘
   * Удержание клавиши (1,2,3,5) включает Слой 1,2,3,4
   */
  [0] = LAYOUT(
    KC_KP_7, KC_KP_8, KC_KP_9,
    KC_KP_4, LT(4, KC_KP_5), KC_KP_6,
    LT(1, KC_KP_1), LT(2, KC_KP_2), LT(3, KC_KP_3)
  ),

  /*
   * Слой 1
   */
  [1] = LAYOUT(
    M(0), M(1), KC_JIGGLER,
    M(2), M(3), RGB_CYCLE ,
    KC_NO, KC_KP_0, KC_KP_ENTER
  ),

};