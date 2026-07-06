#pragma once
#include "Nextion.h"

/*
  QUY TẮC ĐẶT TÊN BIẾN Ở ĐÂY:
  - pid  = Page ID  (đúng bằng ID trang trong Nextion Editor, page đầu = 0)
  - cid  = Component ID (đúng bằng "id" hiển thị trong Attribute panel của Nextion Editor)
  - Tên object thứ 3 ("cb_light1"...) CHỈ để hiển thị debug, không bắt buộc trùng
    với tên bạn đặt trong Nextion Editor.

  QUAN TRỌNG: pid và cid dưới đây là VÍ DỤ MINH HỌA.
  Bạn phải mở lại từng object trong Nextion Editor -> xem Attribute panel -> 
  lấy đúng "id" thật rồi sửa lại các số bên dưới cho khớp.
*/

// ---------------- PAGE 0 ----------------
NexCheckbox cb0_1 = NexCheckbox(0, 8, "c0");
NexCheckbox cb0_2 = NexCheckbox(0, 13, "c1");
NexCheckbox cb0_3 = NexCheckbox(0, 14, "c2");


NexButton   bt0_1 = NexButton(0, 2, "b0");
NexButton   bt0_2 = NexButton(0, 3, "b1");
NexButton   bt0_3 = NexButton(0, 4, "b2");

NexSlider   sl0_1 = NexSlider(0, 7, "h0");
//NexSlider   sl0_2 = NexSlider(0, 12, "sl_brightness");

// Text và Number thường dùng để ESP32 GỬI dữ liệu ra hiển thị,
// nên KHÔNG bắt buộc phải có trong nex_listen_list (trừ khi bạn
// muốn bắt sự kiện chạm vào chính ô Text/Number đó).
NexText     tx0_1 = NexText(0, 5, "t2");   // vd: hiển thị trạng thái dạng chữ
NexNumber   nb0_1 = NexNumber(0, 13, "n_temp");   // vd: hiển thị nhiệt độ dạng số

// ---------------- PAGE 1 ----------------
NexCheckbox cb1_1 = NexCheckbox(1, 2, "c0");
NexCheckbox cb1_2 = NexCheckbox(1, 3, "c1");
NexCheckbox cb1_3 = NexCheckbox(1, 4, "c2");
NexCheckbox cb1_4 = NexCheckbox(1, 5, "c3");


// NexButton   bt1_1 = NexButton(1, 14, "bSave");


// NexSlider   sl1_1 = NexSlider(1, 15, "hMin");
// NexSlider   sl1_2 = NexSlider(1, 16, "hMax");

// NexText     tx0_1 = NexText(0, 17, "tMin");   // vd: hiển thị trạng thái dạng chữ
// NexText     tx0_2 = NexText(0, 18, "tMax");   // vd: hiển thị trạng thái dạng chữ

// ---------------- PAGE 2 ----------------
// NexCheckbox cb2_1 = NexCheckbox(2, 2, "cb_light1_p2");
// NexCheckbox cb2_2 = NexCheckbox(2, 3, "cb_light2_p2");
// NexCheckbox cb2_3 = NexCheckbox(2, 4, "cb_light3_p2");

// NexRadio    rd2_1 = NexRadio(2, 5, "rd_mode1_p2");
// NexRadio    rd2_2 = NexRadio(2, 6, "rd_mode2_p2");
// NexRadio    rd2_3 = NexRadio(2, 7, "rd_mode3_p2");

// NexButton   bt2_1 = NexButton(2, 8, "bt_actionX_p2");
// NexButton   bt2_2 = NexButton(2, 9, "bt_actionY_p2");
// NexButton   bt2_3 = NexButton(2, 10, "bt_actionZ_p2");

// NexSlider   sl2_1 = NexSlider(2, 10, "h0");
// NexSlider   sl2_2 = NexSlider(2, 12, "sl_brightness_p2");

// ---------------- PAGE 4 ----------------
NexWaveform s0 = NexWaveform(3, 1, "s0");
NexText     tx4_1 = NexText(3, 3, "t1");   // vd: hiển thị trạng thái dạng chữ

/*
  Mảng nexListen BẮT BUỘC phải khai báo đủ TẤT CẢ object cần lắng nghe sự kiện.
  Thư viện sẽ chỉ gọi callback cho những object có mặt trong mảng này.
  Kết thúc mảng luôn phải là NULL.
*/
NexTouch *nex_listen_list[] = {
    &cb0_1, &cb0_2, &cb0_3,   &bt0_1, &bt0_2, &bt0_3, &sl0_1, &cb1_1,&cb1_2,&cb1_3,&cb1_4,
    
    NULL
};