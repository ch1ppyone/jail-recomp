#pragma once
#include "jail_create.h"
namespace jail_menu {
static bool create_dialog(float w, float h) {
    const int state = jail_create_state();
    static int previous;
    static double entered;
    static bool exit_selected, armed;
    if (previous != state) {
        previous = state;
        entered = ImGui::GetTime();
        exit_selected = armed = false;
    }
    if (state == JC_IDLE || !active) return false;
    if (w < 1 || h < 1) return true;
    const bool ask = state == JC_ASK, failed = state == JC_ERROR;
    const bool busy = state == JC_WRITING;
    // A mod may replace the game's confirmation strip. Don't mask the guest forever.
    if (busy && ImGui::GetTime()-entered > 10) jail_create_fallback();
    Canvas a=dialog_panel(w,h,Topic::Save);
    const char *title = ask ? tr("Создать файл сохранения?","Create save data?","セーブデータを作成しますか？")
        : failed ? tr("Ошибка записи","Save failed","保存に失敗しました")
        : busy ? tr("Сохранение…","Saving…","保存中…")
        : tr("Сохранение создано","Save data created","セーブデータを作成しました");
    const char *detail = ask ? tr("Здесь будут храниться настройки и прогресс игры.","Your settings and game progress will be stored here.","ゲームの設定と進行状況が保存されます。")
        : failed ? tr("Проверьте свободное место и доступ к папке сохранений.","Check free space and write access to the save folder.","空き容量と保存先のアクセス権を確認してください。")
        : busy ? tr("Не закрывайте игру.","Please keep the game open.","ゲームを終了しないでください。")
        : tr("Настройки и прогресс можно сохранять на этом устройстве.","You can now save your progress on this device.","このデバイスに進行状況を保存できます。");
    a.label(bold,26,226,264,title,white);
    a.label(body,16,226,299,detail,muted);
    if (busy || state == JC_ADVANCE) return true;

    auto down = [](ImGuiKey key){return ImGui::IsKeyDown(key);};
    if (!armed) {
        armed = !down(ImGuiKey_Enter) && !down(ImGuiKey_KeypadEnter) && !down(ImGuiKey_Space) && !down(ImGuiKey_GamepadFaceDown)
             && !down(ImGuiKey_Escape) && !down(ImGuiKey_GamepadFaceRight) && !ImGui::IsMouseDown(0);
    }
    bool accept = armed && (pressed(ImGuiKey_Enter,ImGuiKey_GamepadFaceDown,ImGuiKey_Space,false)
                          || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter,false));
    if (ask && armed) {
        if (pressed(ImGuiKey_LeftArrow,ImGuiKey_GamepadDpadLeft,ImGuiKey_GamepadLStickLeft,false)
            || ImGui::IsKeyPressed(ImGuiKey_Escape,false) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight,false)) exit_selected = true;
        if (pressed(ImGuiKey_RightArrow,ImGuiKey_GamepadDpadRight,ImGuiKey_GamepadLStickRight,false)) exit_selected = false;
    }
    for (int i=ask?0:1; i<2; ++i) {
        const float x = i ? 546 : 384, width = i ? 188 : 150;
        const char *name = !i || failed ? tr("Выйти","Exit","終了") : ask ? tr("Создать","Create","作成") : tr("Продолжить","Continue","続ける");
        if (dialog_button(a,x,334,width,name,exit_selected==!i) && armed) { exit_selected=!i; accept=true; }
    }
    if (accept) {
        if (failed || exit_selected) g_want_quit = true;
        else if (ask) jail_create_accept();
        else jail_create_continue();
    }
    return true;
}
}
