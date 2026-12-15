#pragma once
#include "jail_dialog.h"
namespace jail_menu {
enum class Topic { Save, Options, Fight, Story, System };
static const char *dialog_topic(Topic topic) {
    switch (topic) {
    case Topic::Save: return tr("СОХРАНЕНИЯ","SAVE DATA","セーブデータ");
    case Topic::Options: return tr("НАСТРОЙКИ","SETTINGS","設定");
    case Topic::Fight: return tr("БОЙ","BATTLE","バトル");
    case Topic::Story: return tr("СЮЖЕТ","STORY","ストーリー");
    default: return tr("СИСТЕМА","SYSTEM","システム");
    }
}
static Canvas dialog_panel(float w,float h,Topic topic,float extra=0) {
    const float s=std::fmin(w/960.f,h/544.f);
    Canvas a{ImGui::GetBackgroundDrawList(),s,(h-(544+extra)*s)/2,(w-960*s)/2};
    const ImU32 bg=IM_COL32(9,10,15,255), glow=IM_COL32(60,12,27,255);
    a.d->AddRectFilledMultiColor({0,0},{w,h},glow,bg,bg,bg);
    a.d->AddRectFilled(a.at(194,145),a.at(766,399+extra),IM_COL32(20,21,29,255),9*s);
    a.d->AddRect(a.at(194,145),a.at(766,399+extra),IM_COL32(255,255,255,30),9*s);
    a.line(222,146,304,146,red,3);
    a.iris(245,193);
    a.label(display,18,282,185,"J A I L",white);
    a.label(bold,11,282,203,"TOKYO GHOUL",muted);
    a.label(bold,12,733,194,dialog_topic(topic),muted,1);
    a.line(226,230,734,230,IM_COL32(255,255,255,23),1);
    return a;
}
static bool dialog_button(const Canvas &a,float x,float y,float width,const char *label,bool selected) {
    const ImVec2 p=a.at(x,y),q=a.at(x+width,y+43);
    bool hover=ImGui::IsMouseHoveringRect(p,q,false);
    a.d->AddRectFilled(p,q,selected?IM_COL32(211,18,54,255):IM_COL32(39,41,53,255),5*a.scale);
    if (hover) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        a.d->AddRect(p,q,white,5*a.scale);
    }
    a.label(bold,16,x+width/2,y+21,label,white,.5f);
    return hover && ImGui::IsMouseClicked(0);
}

struct SystemMessage { Topic topic; const char *ru,*en,*jp; };
static const SystemMessage messages[] = {
    {Topic::Save,"Данные загружены.","Save data loaded.","データを読み込みました。"},
    {Topic::Save,"Данные сохранены.","Data saved.","データを保存しました。"},
    {Topic::Save,"Сохранено.","Saved.","保存しました。"},
    {Topic::Save,"Системные данные загружены.","System data loaded.","システムデータを読み込みました。"},
    {Topic::Save,"Системные данные сохранены.","System data saved.","システムデータを保存しました。"},
    {Topic::Save,"Сохранить системные данные?","Save system data?","システムデータを保存しますか？"},
    {Topic::Save,"Сохранить прогресс?","Save game progress?","進行状況を保存しますか？"},
    {Topic::Save,"Новое сохранение?","Create a new save?","新しくセーブしますか？"},
    {Topic::Save,"Создать сохранение?","Create save data?","セーブデータを作成しますか？"},
    {Topic::Save,"Перезаписать файл?","Overwrite this save?","上書きしますか？"},
    {Topic::Save,"Заменить системный файл?","Overwrite system data?","システムデータを上書きしますか？"},
    {Topic::Save,"Удалить файл?","Delete this save?","セーブデータを削除しますか？"},
    {Topic::Save,"Удалено.","Save deleted.","削除しました。"},
    {Topic::Save,"Загрузить файл?","Load this save?","ロードしますか？"},
    {Topic::Save,"Игра загружена.","Game loaded.","ロードしました。"},
    {Topic::Save,"Файл загружен.","Save loaded.","ロードしました。"},
    {Topic::Save,"Быстрое сохранение?","Quick save?","クイックセーブしますか？"},
    {Topic::Save,"Быстрая загрузка","Quick load","クイックロード"},
    {Topic::Save,"Быстрое сохранение создано.\nБыстрые сохранения удаляются при выходе.","Quick save created.\nQuick saves are deleted on exit.","クイックセーブしました。\n終了するとクイックセーブは削除されます。"},
    {Topic::Save,"Быстро загрузить сохранение?\nСтарые быстрые сохранения удалятся.","Quick load?\nPrevious quick saves will be deleted.","クイックロードしますか？\n以前のクイックセーブは削除されます。"},
    {Topic::Save,"Заблокировать сохранение?\nЗащита будет сохранена.","Lock this save?\nThe lock setting will be saved.","ロックしますか？\n保護設定を保存します。"},
    {Topic::Save,"Разблокировать сохранение?\nЗащита будет сохранена.","Unlock this save?\nThe lock setting will be saved.","ロックを解除しますか？\n保護設定を保存します。"},
    {Topic::Save,"Сохранение заблокировано.\nСнимите блокировку.","This save is locked.\nUnlock it first.","ロックされています。\n先にロックを解除してください。"},
    {Topic::Save,"Сохранить результаты прохождения?","Save clear data?","クリアデータを保存しますか？"},
    {Topic::Save,"Сохранить итог игры?\nНачните новую игру с полученными навыками,\nрейтингом и открытыми событиями.","Save clear data?\nCarry skills, rank and unlocked events into a new game.","クリアデータを保存しますか？\nスキル、ランク、解放したイベントを引き継いでゲームを開始できます。"},
    {Topic::Save,"Быстро загрузить файл?\nБыстрые сохранения после этого будут удалены.","Quick load?\nYour quick saves will be deleted.","クイックロードしますか？\nクイックセーブは削除されます。"},
    {Topic::Save,"Системные данные не найдены.\nЗагрузка невозможна.","System data missing.\nUnable to load.","システムデータが見つかりません。\nロードできません。"},
    {Topic::Save,"Операция не удалась.\nСохранение отменено.","Save failed.\nSaving was cancelled.","保存に失敗しました。\nセーブを中止しました。"},
    {Topic::Save,"Сохранение повреждено, его нельзя использовать.\nБудет создано новое.","Save data is corrupted.\nNew save data will be created.","セーブデータが破損しています。\n新しいデータを作成します。"},
    {Topic::Save,"Сохранение принадлежит другому пользователю.\nИспользовать нельзя.\nПри сохранении оно будет перезаписано.","This save belongs to another user.\nIt cannot be loaded. Saving will overwrite it.","別のユーザーのセーブデータです。\nロードできません。保存すると上書きされます。"},
    {Topic::Save,"Сбой операции.\nПовреждённые сохранения будут удалены.","Operation failed.\nCorrupted saves will be deleted.","処理に失敗しました。\n破損したセーブデータは削除されます。"},
    {Topic::Save,"Удаление файла.","Deleting save…","削除中…"},
    {Topic::Save,"Данные удалены.","Data deleted.","削除しました。"},
    {Topic::Save,"Данные записаны.","Data saved.","保存しました。"},
    {Topic::Save,"Операция прервана из-за спящего режима.\nПовторить?","Sleep mode interrupted the operation.\nTry again?","スリープにより中断されました。\n再試行しますか？"},
    {Topic::Save,"Сохранить системные данные?\nПрогресс не сохранится.","Save system data?\nGame progress will not be saved.","システムデータを保存しますか？\n進行状況は保存されません。"},
    {Topic::Options,"Сохранить настройки?","Save settings?","設定を保存しますか？"},
    {Topic::Options,"Отменить изменения?","Discard changes?","変更を破棄しますか？"},
    {Topic::Options,"Применить правки?","Apply changes?","変更を適用しますか？"},
    {Topic::Fight,"Начать бой?","Start battle?","バトルを開始しますか？"},
    {Topic::Fight,"Начать атаку?","Attack now?","攻撃しますか？"},
    {Topic::Fight,"Применить изменения и начать бой?","Apply changes and start battle?","変更を適用してバトルを開始しますか？"},
    {Topic::Fight,"Отменить изменения и начать бой?","Discard changes and start battle?","変更を破棄してバトルを開始しますか？"},
    {Topic::Fight,"Начать бой заново?\nВы уверены?","Restart battle?\nAre you sure?","バトルをやり直しますか？\nよろしいですか？"},
    {Topic::Fight,"Мало очков навыков.","Not enough skill points.","スキルポイントが足りません。"},
    {Topic::Fight,"Уже выбран навык той же стоимости.\nДва таких навыка нельзя экипировать вместе.","A skill with the same cost is already equipped.\nThese skills cannot be equipped together.","同じコストのスキルが選択されています。\n同時に装備できません。"},
    {Topic::Story,"Перейти в это место?","Travel here?","ここに移動しますか？"},
    {Topic::Story,"Перейти к этому моменту в журнале?","Return to this line?","この台詞まで戻りますか？"},
    {Topic::Story,"Данные прохождения будут потеряны.\nВы уверены?","Current progress will be lost.\nAre you sure?","進行状況が失われます。\nよろしいですか？"},
    {Topic::System,"В главное меню?","Return to the title screen?","タイトルに戻りますか？"},
    {Topic::System,"Ожидание загрузки.","Loading…","ロード中…"},
};
static const char *system_message(const char *text, Topic &topic) {
    topic=Topic::Save;
    if (!std::strcmp(text,"Проверка карты памяти...\nНе выключайте питание и не закрывайте приложение."))
        return tr("Проверка сохранений…\nНе закрывайте игру.","Checking save data…\nKeep the game open.","セーブデータを確認中…\nゲームを終了しないでください。");
    if (!std::strcmp(text,"Сохранение данных...\nНе выключайте питание и не закрывайте приложение."))
        return tr("Сохранение данных…\nНе закрывайте игру.","Saving…\nKeep the game open.","保存中…\nゲームを終了しないでください。");
    if (!std::strcmp(text,"Проверка карты памяти.\nНе извлекайте карту памяти."))
        return tr("Проверка сохранений…","Checking save data…","セーブデータを確認中…");
    if (!std::strcmp(text,"На карте памяти нет сохранений."))
        return tr("Сохранения не найдены.","No save data found.","セーブデータが見つかりません。");
    if (!std::strcmp(text,"Ошибка доступа к карте памяти."))
        return tr("Не удалось открыть папку сохранений.","Cannot access the save folder.","保存先にアクセスできません。");
    if (!std::strcmp(text,"Повторить чтение карты памяти?"))
        return tr("Повторить чтение сохранений?","Try reading save data again?","セーブデータの読み込みを再試行しますか？");
    for (const auto &m: messages) if (!std::strcmp(text,m.ru)) {
        topic=m.topic;
        return tr(m.ru,m.en,m.jp);
    }
    topic=Topic::System;
    return text;
}
static bool system_dialog(float w,float h) {
    JailDialog v;
    if (!active || w<=0 || h<=0 || !jail_dialog_view(&v)) return false;
    Topic topic;
    const char *message=system_message(v.text,topic);
    const float scale=std::fmin(w/960.f,h/544.f);
    const float width=scale*508;
    const char *split=std::strchr(message,'\n');
    const char *detail=split?split+1:nullptr;
    float px=std::fmax(1.f,std::round(24*scale)), secondary, titleHeight, height;
    do {
        secondary=std::fmax(1.f,std::round(px*.75f));
        titleHeight=bold->CalcTextSizeA(px,FLT_MAX,width,message,split).y;
        height=titleHeight;
        if (detail) height+=11*scale+body->CalcTextSizeA(secondary,FLT_MAX,width,detail).y;
        if (height<=220*scale || px<=14*scale || px<=1) break;
        --px;
    } while (true);
    const float extra=std::fmax(0.f,height/scale-68);
    Canvas a=dialog_panel(w,h,topic,extra);
    a.d->AddText(bold,px,a.at(226,251),white,message,split,width);
    if (detail) a.d->AddText(body,secondary,a.at(226,262+titleHeight/scale),muted,detail,nullptr,width);
    if (!v.count) {
        float x=226+413*(.5f+.5f*std::sin((float)ImGui::GetTime()*3));
        a.line(226,356+extra,734,356+extra,IM_COL32(51,53,69,255),3);
        a.line(x,356+extra,x+95,356+extra,red,3);
        return true;
    }
    const char *labels[]={tr("Да","Yes","はい"),tr("Нет","No","いいえ"),tr("Назад","Back","戻る")};
    const float bw=v.count==1?188:152;
    for (int i=0;i<v.count;++i) {
        const float x=734-bw-(v.count-1-i)*(bw+12);
        const char *label=v.question?labels[i]:tr("Продолжить","Continue","続ける");
        if (dialog_button(a,x,334+extra,bw,label,i==v.selected)) jail_dialog_click(v.serial,i);
    }
    return true;
}
}
