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
// Магическое число, которое пишем в EEPROM после первой настройки, для определения первого включения после очистик EEPROM
#define EECONFIG_INIT_MAGIC 0x55

static uint32_t jiggle_callback(uint32_t trigger_time, void *cb_arg);

void keyboard_post_init_user(void) {
    // Читаем пользовательский байт. Если он не равен магическому числу,
    // значит клавиатура только прошита или EEPROM сброшен — задаём настройки по умолчанию.
    if (eeconfig_read_user() != EECONFIG_INIT_MAGIC) {
        // Записываем в EEPROM бледно-жёлтый с яркостью 25
        rgb_matrix_sethsv(26, 143, 25);   // (hue, sat, val)
        // Включаем режим Solid Color (номер 1) и саму подсветку – сохраняем в EEPROM
        rgb_matrix_mode(1);
        rgb_matrix_enable();
        // Сохраняем магическое число, чтобы больше не заходить сюда
        eeconfig_update_user(EECONFIG_INIT_MAGIC);
    }
    // В противном случае ничего не делаем – настройки восстановятся из EEPROM автоматически

    // ---- ЗАПУСК ДЖИТТЕРА ПО УМОЛЧАНИЮ ----
    jiggle_token = defer_exec(300000, jiggle_callback, NULL); // первый вызов через 5 минут
    jiggler_active = true;

    // ---- ПРИНУДИТЕЛЬНО ВКЛЮЧАЕМ МАТРИЦУ, ЕСЛИ ОНА ВЫКЛЮЧЕНА (ЧТОБЫ ИНДИКАТОР ГОРЕЛ) ----
    if (!rgb_matrix_is_enabled()) {
        rgb_matrix_enable_noeeprom();          // включаем без записи в EEPROM
        rgb_matrix_mode_noeeprom(1);           // режим Solid Color
        rgb_matrix_sethsv_noeeprom(0, 0, 0);   // все светодиоды чёрные
    }
}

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
        if (!rgb_matrix_is_enabled()) {
            // Подсветка выключена → включаем первый эффект (Solid Color)
            rgb_matrix_enable();
            rgb_matrix_mode(1);
        } else {
            uint8_t cur_mode = rgb_matrix_get_mode();
            // Пытаемся переключиться на следующий режим
            rgb_matrix_mode(cur_mode + 1);
            // Если после этого режим остался прежним, мы были на последнем,
            // значит следующего нет – выключаем матрицу
            if (rgb_matrix_get_mode() == cur_mode) {
                rgb_matrix_disable();
            }
        }
        return false;
    }

    return true;
}

// Индикатор на RGB-подсветке: когда джиттер активен, первая клавиша горит зелёным
bool rgb_matrix_indicators_user(void) {
    if (jiggler_active) {
        // Устанавливаем цвет светодиода [0,0] (матрица 0,0 — это верхняя правая клавиша "9")
        rgb_matrix_set_color( 0, 0, 64, 0); // Зеленый (R=0, G=127, B=0)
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
    KC_KP_4, KC_KP_5, KC_KP_6,
    LT(1, KC_KP_1), LT(2, KC_KP_2), LT(3, KC_KP_3)
  ),

  /*
   * Слой 1
   */
  [1] = LAYOUT(
    KC_NO, KC_NO, KC_JIGGLER,
    KC_NO, KC_NO, RGB_CYCLE ,
    KC_NO, KC_KP_0, KC_KP_ENTER
  ),

  /*
   * Слой 2
   */
  [2] = LAYOUT(
    KC_NO, KC_NO, KC_NO,
    RM_VALU, KC_NO, RM_VALD,
    RM_SPDU, KC_NO, RM_SPDD
  ),

  [3] = LAYOUT(
    KC_NO, KC_NO, KC_NO,
    KC_NO, KC_NO, KC_NO,
    KC_NO, KC_NO, KC_NO
  )
};