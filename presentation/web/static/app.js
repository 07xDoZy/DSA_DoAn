// Trang web chỉ hiển thị: mọi kết quả do lớp ThuVien (C++) trả về qua /api/...
// Ngoại lệ duy nhất là hình vẽ đống ở trang YC5: dựng lại từng bước theo core/quan_tam.cpp
// để xem được trạng thái giữa chừng, rồi đối chiếu với kết quả của C++.
"use strict";

const $ = (s, goc = document) => goc.querySelector(s);
const thoat = s => String(s).replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
const so = n => Number(n).toLocaleString("vi-VN");
const ngay = v => v ? `${String(v % 100).padStart(2, "0")}/${String(Math.floor(v / 100) % 100).padStart(2, "0")}/${Math.floor(v / 10000)}` : "";
const raO = v => `${Math.floor(v / 10000)}-${String(Math.floor(v / 100) % 100).padStart(2, "0")}-${String(v % 100).padStart(2, "0")}`;
const tuO = s => Number(s.replaceAll("-", ""));
const congNgay = (v, n) => {
  const d = new Date(Math.floor(v / 10000), Math.floor(v / 100) % 100 - 1, v % 100 + n);
  return d.getFullYear() * 10000 + (d.getMonth() + 1) * 100 + d.getDate();
};
const thoiGian = us => us < 1 ? `${so(Math.round(us * 1000))} ns` : us < 1000 ? `${us.toLocaleString("vi-VN", { maximumFractionDigits: 1 })} µs`
  : `${(us / 1000).toLocaleString("vi-VN", { maximumFractionDigits: 1 })} ms`;
const linkSach = ma => `<a class="ma" href="#tra-cuu/${encodeURIComponent(ma)}">${thoat(ma)}</a>`;

const moiTruoc = ds => ds.slice().sort((a, b) => b.han - a.han);

async function hoi(duong, tham = {}) {
  const t = await fetch(`/api/${duong}?${new URLSearchParams(tham)}`);
  if (!t.ok) throw new Error("Máy chủ trả lỗi " + t.status);
  return t.json();
}
async function lam(viec, tham = {}) {
  const t = await fetch(`/api/${viec}`, { method: "POST", headers: { "X-Thu-Vien": "1" }, body: new URLSearchParams(tham) });
  if (!t.ok) throw new Error("Máy chủ trả lỗi " + t.status);
  const kq = await t.json();
  bao(kq.ok ? moTa(viec, tham, kq) : kq.tin, kq.ok);
  await capNhatTrangThai();
  return kq;
}
// Câu thông báo cho một thao tác thành công.
function moTa(viec, tham, kq) {
  const p = kq.phieu, x = kq.trao_tiep;
  switch (viec) {
    case "muon": return `${p.thanh_vien} đã mượn ${p.tai_lieu}, phiếu ${p.ma}, hạn trả ${ngay(p.han)}.`;
    case "tra": return `Đã nhận trả phiếu ${p.ma}.` + (x ? ` ${x.thanh_vien} đứng đầu hàng chờ được mượn ngay, phiếu ${x.ma}.` : "");
    case "gia-han": return `Đã gia hạn phiếu ${p.ma} đến ${ngay(p.han)}.`;
    case "dat-truoc": return `${tham.thanh_vien.trim()} đứng thứ ${kq.vi_tri} trong hàng chờ ${tham.ma.trim()}.`;
    case "huy-dat-truoc": return `Đã hủy đặt trước của ${tham.thanh_vien}.`;
    case "them-tai-lieu": return `Đã thêm tài liệu ${tham.ma.trim()}.`;
    default: return kq.tin;
  }
}
let henTat = 0;
function bao(chu, dung = true) {
  const p = document.createElement("p");
  p.textContent = chu;
  if (!dung) p.className = "sai";
  $("#tin").replaceChildren(p);
  clearTimeout(henTat);
  henTat = setTimeout(() => p.remove(), 6000);
}

// ----- Các mảnh giao diện dùng chung -----

const dau = (ten, chu) => `<header class="dau"><h1>${ten}</h1><p>${chu}</p></header>`;
const CAU_TRUC = {
  mc1: ["Bảng băm nối chuỗi", "core/bang_bam.h", "TV1, Ngọc Nhung"],
  mc2: ["Mảng đã sắp và tìm nhị phân", "core/han_tra.cpp", "TV2, Thanh Kiều"],
  yc3: ["Hàng đợi liên kết đơn", "core/hang_cho.cpp", "TV3, Hương Giang"],
  yc4: ["Danh sách liên kết đôi, tối đa N nút", "core/gan_day.cpp", "TV4, Phước Lộc"],
  yc5: ["Đống nhỏ nhất, tối đa K phần tử", "core/quan_tam.cpp", "TV5, Thảo Nguyên"],
};
const benTrong = (ma, than) => `<section class="mint" aria-label="Bên trong cấu trúc"><div><h2>${CAU_TRUC[ma][0]}</h2>
  <p class="nguon"><code>${CAU_TRUC[ma][1]}</code>, phụ trách: ${CAU_TRUC[ma][2]}</p></div>${than}</section>`;
const doDuoc = (us, chu) => `<p class="do"><b>${thoiGian(us)}</b>${chu}</p>`;
const conBan = t => t.con ? `<span class="nhan">Còn ${t.con}/${t.so_ban}</span>` : `<span class="nhan tre">Hết bản</span>`;
const hanNhan = (p, homNay) => `<span class="nhan ${p.han < homNay ? "tre" : ""}">${ngay(p.han)}</span>`;
const NUT_NULL = `<span class="noi">→</span><span class="rong">null</span>`;

const bangPhieu = (ds, homNay, nut, anMa) => `<div class="cuon"><table><thead><tr><th>Phiếu</th>${anMa ? "" : "<th>Tài liệu</th>"}<th>Thành viên</th><th>Hạn trả</th>${nut ? "<th></th>" : ""}</tr></thead><tbody>
  ${ds.map(p => `<tr><td class="ma">${thoat(p.ma)}</td>${anMa ? "" : `<td>${linkSach(p.tai_lieu)}</td>`}<td class="ma">${thoat(p.thanh_vien)}</td><td>${hanNhan(p, homNay)}</td>${nut
    ? `<td><span class="viec-phieu"><button class="nho phu" data-viec="gia-han" data-ma="${thoat(p.ma)}" title="Gia hạn thêm 7 ngày">Gia hạn</button><button class="nho" data-viec="tra" data-ma="${thoat(p.ma)}">Trả</button></span></td>` : ""}</tr>`).join("")}
  </tbody></table></div>`;

// ----- Tổng quan -----

let TQ = null;  // số liệu tổng quan mới nhất

async function capNhatTrangThai() {
  TQ = await hoi("tong-quan");
  $("#trang-thai").textContent = TQ.chua_luu ? "Có thay đổi chưa lưu" : `Đã lưu. ${so(TQ.tai_lieu)} tài liệu`;
  $("#nut-luu").disabled = $("#nut-nap").disabled = !TQ.chua_luu;
}

function veKeSach(ds) {
  const W = 1100, H = 330, san = 292, dai = ds.length ? ds[0].luot : 1;
  const mau = ["#c2255c", "#5fd0ad", "#f783ac", "#ffffff", "#0a6651", "#f9a8c4", "#a6ead2"];
  const chu = ["#fff", "#3a1a2a", "#3a1a2a", "#c2255c", "#fff", "#3a1a2a", "#0a6651"];
  let x = 54;
  const sach = ds.map((t, i) => {
    const r = 48 + (i * 7) % 15, c = 110 + 150 * t.luot / dai, m = i % mau.length, y = san - c;
    const s = `<g class="sach" role="link" tabindex="0" data-ma="${thoat(t.ma)}" aria-label="${thoat(t.ma)}, ${t.luot} lượt mượn"><title>${thoat(t.ten)} (${thoat(t.ma)}): ${t.luot} lượt mượn</title>
      <rect x="${x}" y="${y}" width="${r}" height="${c}" rx="4" fill="${mau[m]}"/>
      <rect x="${x + r - 7}" y="${y}" width="7" height="${c}" rx="3" fill="#3a1a2a" opacity=".12"/>
      <rect x="${x}" y="${y + 14}" width="${r}" height="4" fill="${chu[m]}" opacity=".45"/>
      <text x="${x + r / 2 - 2}" y="${san - 14}" fill="${chu[m]}" font-size="15" font-weight="700" text-anchor="middle">${t.luot}</text>
      <text transform="translate(${x + r / 2 + 3} ${san - 36}) rotate(-90)" fill="${chu[m]}" font-size="15" font-family="Consolas, monospace">${thoat(t.ma.slice(0, 10))}</text></g>`;
    x += r + 5;
    return s;
  }).join("");
  // Chậu cây chặn cuối hàng sách
  const cx = Math.min(x + 74, 1000);
  const cay = `<g><path d="M${cx} ${san - 70}q-52 -22 -44 -92q46 14 44 92z" fill="#5fd0ad"/><path d="M${cx} ${san - 70}q54 -30 38 -112q-52 26 -38 112z" fill="#0a6651"/>
    <path d="M${cx} ${san - 66}q-8 -70 6 -134q22 62 -6 134z" fill="#a6ead2"/>
    <path d="M${cx - 38} ${san - 72}h76l-10 72h-56z" fill="#fff"/><path d="M${cx + 14} ${san - 72}h24l-10 72h-20z" fill="#f3d5df"/><rect x="${cx - 43}" y="${san - 80}" width="86" height="14" rx="5" fill="#c2255c"/></g>`;
  return `<svg viewBox="0 0 ${W} ${H}" role="group" aria-label="Kệ sách: ${ds.length} tài liệu được mượn nhiều nhất, sách càng cao lượt mượn càng nhiều">
    ${sach}${cay}<rect x="26" y="${san}" width="${W - 52}" height="14" rx="4" fill="#fff"/><rect x="26" y="${san + 10}" width="${W - 52}" height="8" rx="4" fill="#f0aac0"/></svg>`;
}

async function trangTongQuan() {
  const [top, sap, gan] = await Promise.all([hoi("quan-tam", { k: 14 }), hoi("han-tra", { tu: TQ.hom_nay, den: TQ.tuan_toi }), hoi("gan-day")]);
  return `<header class="dau"><h1>Kệ sách hôm nay, ${ngay(TQ.hom_nay)}</h1>
    <p>Mỗi gáy sách là một tài liệu đang được mượn nhiều nhất. Sách càng cao, lượt mượn càng nhiều; bấm vào sách để tra cứu.</p></header>
  <div class="ke-sach">${top.ds.length ? veKeSach(top.ds) : `<div class="trong"><p>Thư viện chưa có lượt mượn nào.</p><a class="nut" href="#danh-muc">Thêm tài liệu</a></div>`}</div>
  <div class="so-lieu">
    <div><span class="so">${so(TQ.tai_lieu)}</span>tài liệu</div>
    <div><span class="so">${so(TQ.chua_tra)}</span>phiếu chưa trả</div>
    <div class="tre"><span class="so">${so(TQ.qua_han)}</span>phiếu quá hạn</div>
    <div><span class="so">${so(TQ.sap_den)}</span>đến hạn trong 7 ngày</div>
    <div><span class="so">${so(TQ.luot_cho)}</span>lượt đang chờ</div>
  </div>
  <div class="doi">
    <section><h2>Sắp đến hạn trả</h2>${sap.ds.length ? bangPhieu(sap.ds.slice(0, 7), TQ.hom_nay) : `<p class="mo">Không có phiếu nào đến hạn trong 7 ngày tới.</p>`}
      <p style="margin-top:14px"><a href="#han-tra">Xem theo khoảng ngày khác</a></p></section>
    <section><h2>Vừa mượn, trả trong phiên này</h2>${gan.ds.length ? `<div class="cuon"><table><tbody>${gan.ds.slice(0, 7).map(m =>
      `<tr><td>${linkSach(m.ma)}</td><td>${thoat(m.ten)}</td><td><span class="nhan ${m.viec === "Trả" ? "" : "tre"}">${m.viec}</span></td></tr>`).join("")}</tbody></table></div>`
      : `<div class="trong"><p>Chưa có lượt nào từ lúc mở chương trình.</p><a class="nut" href="#muon-tra">Cho mượn một tài liệu</a></div>`}</section>
  </div>`;
}

// ----- MC1 -----

async function trangTraCuu(ma) {
  const khung = than => dau("Tra cứu theo mã", "Nhập đúng mã để lấy ra một tài liệu, dù thư viện có bao nhiêu tài liệu.") + `
    <form class="hong ngang" data-nop="tra-cuu"><label style="grid-column:span 2">Mã tài liệu<input id="o-ma" name="ma" value="${thoat(ma)}" placeholder="TL000123" autocomplete="off" required></label><button>Tra cứu</button></form>${than}`;
  if (!ma) {
    const goiY = await hoi("quan-tam", { k: 4 });
    return khung(goiY.ds.length ? `<div class="hang"><span class="mo">Thử với:</span>${goiY.ds.map(t => `<a class="nut chip ma" href="#tra-cuu/${encodeURIComponent(t.ma)}">${thoat(t.ma)}</a>`).join("")}<a class="nut chip ma" href="#tra-cuu/TL999999">TL999999</a></div>` : "");
  }
  const kq = await hoi("tai-lieu", { ma });
  const t = kq.tai_lieu, v = kq.minh_hoa;
  const the = kq.co ? `<section class="the-sach"><p class="ma">${thoat(t.ma)}</p><h2>${thoat(t.ten)}</h2><p>${thoat(t.tac_gia)}</p>
      <dl><div><dt>Trên kệ</dt><dd>${t.con}/${t.so_ban}</dd></div><div><dt>Lượt mượn</dt><dd>${so(t.luot)}</dd></div><div><dt>Đang chờ</dt><dd>${kq.cho.length}</dd></div></dl></section>
      <div class="hang"><a class="nut" href="#${t.con ? "muon-tra" : "hang-cho"}/${encodeURIComponent(t.ma)}">${t.con ? "Cho mượn" : "Đặt trước"}</a></div>
      ${kq.dang_muon.length ? `<section><h2>Phiếu đang mượn</h2>${bangPhieu(moiTruoc(kq.dang_muon), TQ.hom_nay, true, true)}</section>` : ""}`
    : `<div class="trong"><h2 style="margin:0">Không có mã ${thoat(ma)}</h2><p>Bảng băm chỉ xem một ô rồi kết luận, không phải duyệt cả thư viện.</p></div>`;
  const cacO = v.cac_o.map((o, i) => {
    const dung = v.o_dau + i === v.o;
    return `<div class="${dung ? "dung" : ""}"><span class="chi-so">${v.o_dau + i}</span><span class="chuoi">${o.length
      ? o.map((m, j) => `${j ? '<span class="noi">→</span>' : ""}<span class="nut-ds ${dung && m === ma ? "chinh" : ""}">${thoat(m)}</span>`).join("") + NUT_NULL : '<span class="rong">null</span>'}</span></div>`;
  }).join("");
  const soSanh = kq.co ? v.cac_o[v.o - v.o_dau].indexOf(ma) + 1 : v.cac_o[v.o - v.o_dau].length;
  return khung(`<div class="doi"><div class="cot">${the}</div>${benTrong("mc1", `
    ${doDuoc(kq.us, "cho một lần tìm, trung bình 2.000 lần chạy trong C++")}
    <ol class="buoc-bam"><li><span>Băm FNV-1a</span><b class="ma">${v.bam}</b></li><li><span>Lấy số ô</span><b class="ma">h &amp; (${v.so_o} − 1) = ${v.o}</b></li>
      <li><span>So trong ô</span><b>${soSanh} mã, thay vì ${so(v.n)} mã nếu quét</b></li></ol>
    <div><h3>Ô ${v.o} và các ô bên cạnh</h3><div class="o-bam">${cacO}</div></div>
    <p class="mo-ta">${so(v.n)} tài liệu trong ${so(v.so_o)} ô, hệ số tải ${(v.n / v.so_o).toLocaleString("vi-VN", { maximumFractionDigits: 2 })}. Chuỗi dài nhất có ${v.chuoi_dai_nhat} nút. Tìm trung bình O(1), xấu nhất O(n).</p>`)}</div>`);
}

// ----- MC2 -----

const khoang = { tu: 0, den: 0, ten: "t7" };

async function trangHanTra() {
  const h = TQ.hom_nay;
  const san = { "qua-han": ["Quá hạn", 0, congNgay(h, -1)], "hom-nay": ["Hôm nay", h, h], "t7": ["7 ngày tới", h, congNgay(h, 7)], "t30": ["30 ngày tới", h, congNgay(h, 30)] };
  if (san[khoang.ten]) [, khoang.tu, khoang.den] = san[khoang.ten];
  const kq = await hoi("han-tra", { tu: khoang.tu, den: khoang.den });
  const v = kq.minh_hoa, pt = x => v ? `${(100 * x / Math.max(1, v.n)).toFixed(3)}%` : "0";
  const ket = kq.loi ? `<div class="trong"><p>${thoat(kq.loi)}</p></div>` : `<section><h2>${so(kq.tong)} phiếu chưa trả, hạn sớm nhất trước</h2>
      ${kq.ds.length ? bangPhieu(kq.ds.slice(0, 50), h, true) : `<p class="mo">Không có phiếu nào trong khoảng này.</p>`}
      ${kq.tong > 50 ? `<p class="mo" style="margin-top:10px">Đang hiện 50 phiếu đầu trong ${so(kq.tong)} phiếu.</p>` : ""}</section>`;
  const trong = kq.loi ? "" : benTrong("mc2", `${doDuoc(kq.us, `để lấy ${so(kq.tong)} phiếu đã có thứ tự`)}
    <div><h3>${so(v.n)} phiếu chưa trả, sắp theo (hạn trả, mã phiếu)</h3>
      <div class="mang"><i style="left:${pt(v.dau)};width:${pt(v.cuoi - v.dau)}"></i></div><div class="truc"><span>0</span><span>lấy vị trí ${so(v.dau)} đến ${so(v.cuoi)}</span><span>${so(v.n)}</span></div></div>
    <div><h3>${v.buoc.length} bước tìm nhị phân tới phiếu đầu tiên của khoảng</h3>
      <ol class="buoc">${v.buoc.map(b => `<li><span><i style="left:${pt(b.trai)};width:${pt(b.phai - b.trai)}"></i><u style="left:${pt(b.giua)}"></u></span><span>${ngay(b.han)}, sang ${b.sang_phai ? "phải" : "trái"}</span></li>`).join("")}</ol></div>
    <p class="mo-ta">Vạch hồng là phần tử giữa. Mỗi bước bỏ đi một nửa, nên truy vấn tốn O(log n + m). Mượn, trả, gia hạn phải dời phần tử: O(n).</p>`);
  return dau("Phiếu theo hạn trả", "Phiếu chưa trả có hạn nằm trong một khoảng ngày, xếp theo hạn trả. Dùng để nhắc trước hạn và tìm phiếu quá hạn.") + `
    <div class="hong cot" style="gap:16px"><div class="hang">${Object.entries(san).map(([k, x]) => `<button class="chip" data-viec="khoang" data-ma="${k}" aria-pressed="${k === khoang.ten}">${x[0]}</button>`).join("")}</div>
    <form class="ngang" data-nop="khoang"><label>Từ ngày<input id="o-tu" type="date" name="tu" value="${khoang.tu ? raO(khoang.tu) : ""}"></label><label>Đến ngày<input id="o-den" type="date" name="den" value="${raO(khoang.den)}" required></label><button>Xem phiếu</button></form></div>
    <div class="doi">${`<div class="cot">${ket}</div>`}${trong}</div>`;
}

// ----- Mượn, trả, gia hạn -----

let thanhVien = "";   // thành viên đang xem ở trang Mượn và trả
let vuaLam = null;    // thao tác thành công gần nhất, để giải thích các cấu trúc đã đổi

function giaiThich() {
  if (!vuaLam) {
    return `<p class="mo-ta">Mỗi lượt mượn hoặc trả làm thay đổi nhiều cấu trúc cùng lúc. Làm một thao tác, danh sách các thay đổi sẽ hiện ở đây.</p>`;
  }
  const { viec, kq } = vuaLam, p = kq.phieu, x = kq.trao_tiep;
  const muon = q => [["MC1", `Bản ghi ${linkSach(q.tai_lieu)}: bớt 1 bản trên kệ, thêm 1 lượt mượn. O(1)`], ["MC2", `Chèn (${ngay(q.han)}, ${thoat(q.ma)}) vào đúng chỗ trong mảng đã sắp. O(n)`],
    ["YC4", `${thoat(q.tai_lieu)} lên đầu danh sách vừa thao tác`], ["YC5", "Không phải làm gì thêm: lượt mượn nằm sẵn trong bản ghi của MC1"]];
  const dong = viec === "muon" ? muon(p)
    : viec === "gia-han" ? [["YC3", "Kiểm tra không có ai đang chờ tài liệu này"], ["MC2", `Gỡ phiếu ${thoat(p.ma)} ra rồi chèn lại với hạn mới ${ngay(p.han)}`]]
    : [["MC1", `Phiếu ${thoat(p.ma)} được đánh dấu đã trả, ${linkSach(p.tai_lieu)} thêm 1 bản trên kệ`], ["MC2", `Xóa phiếu ${thoat(p.ma)} khỏi mảng đã sắp. O(n)`], ["YC4", `${thoat(p.tai_lieu)} lên đầu danh sách vừa thao tác`],
      ["YC3", x ? `Lấy ${thoat(x.thanh_vien)} ở đầu hàng chờ và cho mượn ngay, phiếu mới ${thoat(x.ma)}` : "Hỏi hàng chờ: không có ai, sách về kệ"], ...(x ? muon(x).slice(0, 2) : [])];
  const ten = { muon: `Cho ${thoat(p.thanh_vien)} mượn`, tra: `Nhận trả phiếu ${thoat(p.ma)}`, "gia-han": `Gia hạn phiếu ${thoat(p.ma)}` }[viec];
  return `<div><h3>${ten}</h3>${doDuoc(kq.us, "cho cả thao tác, tính trong C++")}</div><ul class="thay-doi">${dong.map(d => `<li><b>${d[0]}</b><span>${d[1]}</span></li>`).join("")}</ul>`;
}

async function trangMuonTra(ma) {
  const ds = thanhVien ? await hoi("phieu-dang-muon", { thanh_vien: thanhVien }) : null;
  return dau("Mượn và trả", `Mỗi lượt mượn ${TQ.so_ngay_muon} ngày. Trả sách đang có người chờ thì người đầu hàng được mượn ngay.`) + `
  <div class="doi"><div class="cot">
    <form class="hong" data-nop="muon"><h2 style="margin:0">Cho mượn</h2><div class="ngang" style="display:grid;gap:14px"><label>Mã tài liệu<input id="o-muon-ma" name="ma" value="${thoat(ma || "")}" placeholder="TL000123" autocomplete="off" required></label>
      <label>Mã thành viên<input id="o-muon-tv" name="thanh_vien" value="${thoat(thanhVien)}" placeholder="TV00015" autocomplete="off" required></label></div><button>Cho mượn</button></form>
    <form class="hong" data-nop="tra"><h2 style="margin:0">Nhận trả hoặc gia hạn</h2><label>Mã phiếu<input id="o-phieu" name="ma" placeholder="P0000123" autocomplete="off" required></label>
      <div class="hang"><button name="viec" value="tra">Nhận trả</button><button class="phu" name="viec" value="gia-han">Gia hạn 7 ngày</button></div></form>
    <form class="ngang" data-nop="thanh-vien"><label style="grid-column:span 2">Xem phiếu đang mượn của thành viên<input id="o-tv" name="thanh_vien" value="${thoat(thanhVien)}" placeholder="TV00015" autocomplete="off" required></label><button class="phu">Xem phiếu</button></form>
    ${ds ? `<section><h2>${thoat(thanhVien)} đang mượn ${ds.ds.length} tài liệu</h2>${ds.ds.length ? bangPhieu(ds.ds, ds.hom_nay, true) : ""}</section>` : ""}
  </div><section class="mint"><div><h2>Các cấu trúc thay đổi cùng nhau</h2><p class="nguon"><code>core/thu_vien.cpp</code>, phụ trách: TV4, Phước Lộc</p></div>${giaiThich()}</section></div>`;
}

// ----- YC3 -----

async function trangHangCho(ma) {
  const { ds } = await hoi("hang-cho");
  if (!ma && ds.length) ma = ds[0].tai_lieu.ma;
  const kq = ma ? await hoi("tai-lieu", { ma }) : null;
  const t = kq && kq.tai_lieu;
  const hang = kq && kq.co ? (kq.cho.length
    ? `<div class="nguoi"><span class="nut-ds"><small>đầu hàng</small>dau_</span>${kq.cho.map((n, i) => `<span class="noi">→</span><span class="nut-ds ${i ? "" : "chinh"}"><small>${i ? "thứ " + (i + 1) : "được mượn trước"}</small>${thoat(n)}
        <button class="nho phu" data-viec="huy-dat-truoc" data-ma="${thoat(ma)}" data-tv="${thoat(n)}" aria-label="Hủy đặt trước của ${thoat(n)}">Hủy</button></span>`).join("")}${NUT_NULL}</div>`
    : `<div class="trong"><p>Chưa có ai chờ ${thoat(ma)}.</p></div>`) : "";
  return dau("Hàng chờ đặt trước", "Tài liệu hết bản thì xếp hàng. Ai đặt trước được mượn trước, và có người chờ thì không cho gia hạn.") + `
  <div class="doi"><div class="cot">
    <form class="hong" data-nop="dat-truoc"><div class="ngang" style="display:grid;gap:14px"><label>Mã tài liệu<input id="o-cho-ma" name="ma" value="${thoat(ma || "")}" placeholder="TL000123" autocomplete="off" required></label>
      <label>Mã thành viên<input id="o-cho-tv" name="thanh_vien" placeholder="TV00015" autocomplete="off" required></label></div>
      <div class="hang"><button>Đặt trước</button><button type="button" class="phu" data-viec="tim-het-ban">Chọn giúp một tài liệu hết bản</button></div></form>
    ${ds.length ? `<section><h2>${ds.length} tài liệu có người chờ</h2><div class="chon-hang">${ds.slice(0, 30).map(x => `<button data-viec="xem-hang" data-ma="${thoat(x.tai_lieu.ma)}" aria-pressed="${x.tai_lieu.ma === ma}"><span><span class="ma">${thoat(x.tai_lieu.ma)}</span> ${thoat(x.tai_lieu.ten)}</span><span class="nhan">${x.cho.length} người</span></button>`).join("")}</div></section>` : ""}
    ${kq && kq.co && kq.dang_muon.length ? `<section><h2>Ai đang giữ ${thoat(ma)}</h2>${bangPhieu(moiTruoc(kq.dang_muon), TQ.hom_nay, true, true)}<p class="mo" style="margin-top:10px">Bấm Trả để thấy sách chuyển ngay cho người đầu hàng. Nếu vẫn còn người chờ, bấm Gia hạn trên phiếu mới sẽ bị từ chối.</p></section>` : ""}
  </div>${benTrong("yc3", `${t ? `<div><h3>${thoat(t.ma)}, ${thoat(t.ten)}</h3>${conBan(t)}</div>` : kq ? `<p class="mo-ta">Không có tài liệu mang mã ${thoat(ma)}.</p>` : ""}${hang}
    <p class="mo-ta">Thêm vào cuối và lấy ra ở đầu đều O(1) nhờ giữ con trỏ đầu và cuối. Hủy một người ở giữa phải đi dọc hàng: O(L), với L là số người chờ của riêng tài liệu đó.</p>`)}</div>`;
}

// ----- YC4 -----

async function trangGanDay() {
  const kq = await hoi("gan-day");
  const gio = g => new Date(g * 1000).toLocaleTimeString("vi-VN");
  const nut = kq.ds.map((m, i) => `${i ? '<span class="noi">⇄</span>' : ""}<span class="nut-ds ${i ? "" : "chinh"}">${i ? "" : "<small>mới nhất</small>"}${thoat(m.ma)}<small>${m.viec} ${gio(m.giay)}</small></span>`).join("");
  return dau("Vừa mượn, trả", `${kq.n} tài liệu khác nhau được thao tác gần nhất, mới nhất trước. Danh sách bắt đầu lại mỗi khi mở chương trình.`) + `
  <div class="doi"><section>${kq.ds.length ? `<h2>${kq.ds.length} tài liệu</h2><div class="cuon"><table><thead><tr><th class="phai">#</th><th>Mã</th><th>Tên</th><th>Việc</th><th>Lúc</th></tr></thead><tbody>
    ${kq.ds.map((m, i) => `<tr><td class="phai">${i + 1}</td><td>${linkSach(m.ma)}</td><td>${thoat(m.ten)}</td><td><span class="nhan ${m.viec === "Trả" ? "" : "tre"}">${m.viec}</span></td><td>${gio(m.giay)}</td></tr>`).join("")}</tbody></table></div>`
    : `<div class="trong"><p>Chưa có lượt mượn, trả nào trong phiên này.</p><a class="nut" href="#muon-tra">Cho mượn một tài liệu</a></div>`}
    <form class="hong ngang" data-nop="muon-nhanh" style="margin-top:22px"><label>Thử cho mượn nhanh<input id="o-nhanh" name="ma" placeholder="TL000123" autocomplete="off" required></label><button>Cho TV00001 mượn</button></form></section>
  ${benTrong("yc4", `${kq.ds.length ? `<div class="nguoi">${nut}</div>` : `<div class="trong"><p>Danh sách đang rỗng: <code>dau_ = cuoi_ = null</code></p></div>`}
    <p class="mo-ta">Đang có ${kq.ds.length}/${kq.n} nút. Thao tác lại một tài liệu đã có thì gỡ nút đó ra và nối lên đầu: đổi vài con trỏ, O(1). Khi đủ ${kq.n} nút, nút cuối bị bỏ. Tìm theo mã đi dọc danh sách, tối đa ${kq.n} phép so sánh.</p>`)}</div>`;
}

// ----- YC5 -----

let K = 10, buocDong = -1, lichSu = [], soXet = 0;

// Dựng lại BoChonTopK của core/quan_tam.cpp, chép trạng thái đống sau mỗi lần thay đổi.
function chayDong(day, k) {
  const a = [], ls = [];
  const sau = (x, y) => x[1] !== y[1] ? x[1] < y[1] : x[0] > y[0];
  const doi = (i, j) => { [a[i], a[j]] = [a[j], a[i]]; };
  const vao = m => { a.push(m); for (let i = a.length - 1; i > 0;) { const c = (i - 1) >> 1; if (!sau(a[i], a[c])) break; doi(i, c); i = c; } };
  const boGoc = () => {
    const cuoi = a.pop();
    if (!a.length) return;
    a[0] = cuoi;
    for (let i = 0; ;) { let n = i; for (const c of [2 * i + 1, 2 * i + 2]) if (c < a.length && sau(a[c], a[n])) n = c; if (n === i) return; doi(i, n); i = n; }
  };
  day.forEach((m, i) => {
    if (a.length < k) { vao(m); ls.push({ i, m, bo: null, a: a.slice() }); }
    else if (sau(a[0], m)) { const bo = a[0]; boGoc(); vao(m); ls.push({ i, m, bo, a: a.slice() }); }
  });
  return ls;
}

function veDong(b) {
  const W = 620, tang = Math.floor(Math.log2(b.a.length)) + 1, H = tang * 84 + 8;
  const vt = b.a.map((_, i) => { const t = Math.floor(Math.log2(i + 1)), o = i + 1 - 2 ** t; return [W * (o + .5) / 2 ** t, 34 + t * 84]; });
  const r = tang > 3 ? 36 : 44;
  return `<p class="mo-ta" id="chu-dong">Tài liệu thứ ${so(b.i + 1)} trong ${so(soXet)} tài liệu có lượt mượn: <b class="ma">${thoat(b.m[0])}</b> (${b.m[1]} lượt) ${b.bo ? `thay gốc <b class="ma">${thoat(b.bo[0])}</b> (${b.bo[1]} lượt)` : "vào đống, vì đống chưa đủ K"}.</p>
  <div class="dong"><svg viewBox="0 0 ${W} ${H}" role="img" aria-label="Đống nhỏ nhất dạng cây, gốc là ${thoat(b.a[0][0])}">
    ${b.a.map((_, i) => i ? `<line x1="${vt[i][0]}" y1="${vt[i][1]}" x2="${vt[(i - 1) >> 1][0]}" y2="${vt[(i - 1) >> 1][1]}" stroke="#5fd0ad" stroke-width="3"/>` : "").join("")}
    ${b.a.map((m, i) => { const [x, y] = vt[i], moi = m[0] === b.m[0]; return `<g><rect x="${x - r}" y="${y - 26}" width="${2 * r}" height="52" rx="12" fill="${i ? "#fff" : "#c2255c"}" stroke="${moi ? "#3a1a2a" : i ? "#5fd0ad" : "#c2255c"}" stroke-width="${moi ? 4 : 2}"/>
      <text x="${x}" y="${y - 1}" text-anchor="middle" font-size="20" font-weight="700" fill="${i ? "#3a1a2a" : "#fff"}">${m[1]}</text><text x="${x}" y="${y + 17}" text-anchor="middle" font-size="17" font-family="Consolas, monospace" fill="${i ? "#3a1a2a" : "#fff"}">${thoat(m[0].slice(-6))}</text></g>`; }).join("")}</svg></div>`;
}

async function trangQuanTam() {
  const ve = K <= 15, kq = await hoi("quan-tam", { k: K, ve: ve ? 1 : 0 });
  const nhat = kq.ds && kq.ds.length ? kq.ds[0].luot : 1;
  lichSu = kq.day ? chayDong(kq.day, K) : [];
  soXet = kq.day ? kq.day.length : 0;
  buocDong = lichSu.length - 1;
  let khop = "";
  if (lichSu.length) {
    const cuoi = lichSu[buocDong].a.slice().sort((x, y) => y[1] - x[1] || (x[0] < y[0] ? -1 : 1)).map(m => m[0]).join();
    khop = cuoi === kq.ds.map(t => t.ma).join() ? "Đống vẽ ở đây khớp với kết quả của C++." : "Hình vẽ không khớp với kết quả của C++.";
  }
  const trong = lichSu.length ? `<label>Kéo để xem đống thay đổi qua ${lichSu.length} lần<input id="o-buoc" type="range" min="0" max="${buocDong}" value="${buocDong}"></label><div id="ve-dong">${veDong(lichSu[buocDong])}</div>`
    : `<p class="mo-ta">${kq.loi ? "" : ve ? "Dữ liệu quá lớn hoặc chưa có lượt mượn nên không vẽ đống." : "Chọn K từ 15 trở xuống để xem hình đống."}</p>`;
  return dau("Được mượn nhiều nhất", "K tài liệu có nhiều lượt mượn nhất, để quyết định mua thêm bản. Bằng lượt thì mã nhỏ đứng trước.") + `
  <div class="doi"><div class="cot"><form class="hong ngang" data-nop="quan-tam"><label>Số tài liệu K<input id="o-k" name="k" type="number" min="1" max="100" value="${K}" required></label><button>Xem bảng xếp hạng</button></form>
    ${kq.loi ? `<div class="trong"><p>${thoat(kq.loi)}</p></div>` : `<ol class="hang-top">${kq.ds.map((t, i) => `<li><a href="#tra-cuu/${encodeURIComponent(t.ma)}"><span class="thu">${i + 1}</span><span><span class="ma">${thoat(t.ma)}</span> ${thoat(t.ten)}<span class="cot-dai" style="display:block;width:${100 * t.luot / nhat}%"></span></span><span class="phai">${t.luot}</span></a></li>`).join("")}</ol>`}</div>
  ${benTrong("yc5", `${kq.loi ? "" : doDuoc(kq.us, `để duyệt ${so(kq.n)} tài liệu và giữ lại ${kq.ds.length}`)}${trong}
    <p class="mo-ta">Mỗi nút ghi lượt mượn và 6 ký tự cuối của mã. Gốc màu hồng là tài liệu kém nhất đang giữ, nên chỉ cần so với gốc: O(n log K). ${khop}</p>
    <p class="mo-ta"><b>Xung đột với MC1:</b> bảng băm không có thứ tự theo lượt mượn. Nhóm không duy trì thứ tự đó mà chỉ tính khi cần xem, vì lượt mượn xảy ra nhiều hơn lượt xem báo cáo.</p>`)}</div>`;
}

// ----- Danh mục -----

const dm = { tim: "", loc: "", trang: 1 };

async function trangDanhMuc() {
  const kq = await hoi("danh-sach", dm);
  dm.trang = kq.trang;
  const loc = { "": "Tất cả", "con-ban": "Còn bản", "het-ban": "Hết bản", "co-cho": "Có người chờ" };
  return dau("Danh mục tài liệu", "Dùng để chọn mã khi làm việc trên web. Lọc ở đây duyệt cả danh mục, khác với tra cứu theo mã của MC1.") + `
  <div class="hong cot" style="gap:16px"><form class="ngang" data-nop="danh-muc"><label style="grid-column:span 2">Mã, tên hoặc tác giả<input id="o-tim" name="tim" value="${thoat(dm.tim)}" placeholder="Giải thuật" autocomplete="off"></label><button>Lọc danh mục</button><button type="button" class="phu" data-viec="mo-them">Thêm tài liệu</button></form>
    <div class="hang">${Object.entries(loc).map(([k, x]) => `<button class="chip" data-viec="loc" data-ma="${k}" aria-pressed="${k === dm.loc}">${x}</button>`).join("")}</div></div>
  <section><h2>${so(kq.tong)} tài liệu</h2>${kq.ds.length ? `<div class="cuon"><table><thead><tr><th>Mã</th><th>Tên</th><th>Tác giả</th><th>Trên kệ</th><th class="phai">Lượt mượn</th></tr></thead><tbody>
    ${kq.ds.map(t => `<tr><td>${linkSach(t.ma)}</td><td>${thoat(t.ten)}</td><td>${thoat(t.tac_gia)}</td><td>${conBan(t)}</td><td class="phai">${so(t.luot)}</td></tr>`).join("")}</tbody></table></div>
    <div class="hang" style="margin-top:16px"><button class="phu nho" data-viec="trang" data-ma="-1" ${kq.trang <= 1 ? "disabled" : ""}>Trang trước</button><span>Trang ${so(kq.trang)}/${so(kq.so_trang)}</span><button class="phu nho" data-viec="trang" data-ma="1" ${kq.trang >= kq.so_trang ? "disabled" : ""}>Trang sau</button></div>`
    : `<div class="trong"><p>Không có tài liệu nào khớp. Chữ hoa và chữ thường được phân biệt.</p></div>`}</section>`;
}

function moHopThem() {
  $("#hop").innerHTML = `<form data-nop="them-tai-lieu"><h2 style="margin:0">Thêm tài liệu</h2><label>Mã tài liệu<input id="o-them-ma" name="ma" placeholder="TL900001" autocomplete="off" required maxlength="40"></label>
    <label>Tên<input id="o-them-ten" name="ten" required maxlength="100"></label><label>Tác giả<input id="o-them-tg" name="tac_gia" maxlength="100"></label><label>Số bản<input id="o-them-so" name="so_ban" type="number" min="1" max="1000" value="1" required></label>
    <div class="hang"><button>Thêm tài liệu</button><button type="button" class="phu" data-viec="dong">Đóng</button></div></form>`;
  $("#hop").showModal();
}

// ----- Hiệu năng -----

// Số đo trong báo cáo D5 mục 3, mốc 100.000 tài liệu và 200.000 phiếu, đơn vị µs.
// Số cuối là tỉ lệ ghi trong báo cáo, tính từ số đo chưa làm tròn.
const D5 = [["MC1: tìm một tài liệu theo mã", 0.077, 299.934, "Bảng băm", "Quét tuyến tính", 3912], ["MC2: phiếu đến hạn trong 1 ngày", 18.5, 371.3, "Cách của nhóm", "Quét tuyến tính", 20],
  ["MC2: phiếu đến hạn trong 7 ngày", 144.6, 592.7, "Cách của nhóm", "Quét tuyến tính", 4], ["Nạp 89.886 phiếu chưa trả", 23800, 5916500, "Sắp xếp trộn", "Chèn từng phiếu"]];
const tiLe = (ta, kia) => { const l = kia / Math.max(ta, 1e-9); return l >= 10 ? Math.round(l) : Math.round(l * 10) / 10; };
const capCot = ([ten, ta, kia, tenTa, tenKia, lan]) => `<div class="cap"><h3>${ten} <span class="lan">nhanh hơn ${so(lan || tiLe(ta, kia))} lần</span></h3>
  <div class="dong-cot ta"><span>${tenTa}</span><span class="ray"><i style="width:${Math.min(100, 100 * ta / Math.max(ta, kia))}%"></i></span><span>${thoiGian(ta)}</span></div>
  <div class="dong-cot"><span>${tenKia}</span><span class="ray"><i style="width:${Math.min(100, 100 * kia / Math.max(ta, kia))}%"></i></span><span>${thoiGian(kia)}</span></div></div>`;

async function trangHieuNang() {
  return dau("Hiệu năng ở 100.000 tài liệu", "Cách làm của nhóm so với cách làm đơn giản, trên cùng dữ liệu và cùng kết quả.") + `
  <div class="doi"><section class="so-sanh">${D5.map(capCot).join("")}<p class="mo">Số đo của TV1 ngày 21/12/2026, báo cáo D5 mục 3: GitHub Codespaces, GCC 13.3, bản Release. Độ dài cột theo đúng tỷ lệ.</p></section>
  <section class="mint"><div><h2>Đo ngay trên máy này</h2><p class="nguon"><code>presentation/web/api.cpp</code></p></div>
    <p class="mo-ta">Chạy lại phép so sánh trên ${so(TQ.tai_lieu)} tài liệu và ${so(TQ.phieu)} phiếu đang mở. Dữ liệu càng nhỏ, chênh lệch càng ít.</p>
    <button data-viec="do" style="justify-self:start">Chạy phép đo</button><div id="kq-do"></div></section></div>`;
}

// ----- Kiến trúc -----

async function trangKienTruc() {
  const o = [["MC1", "mc1", "Tìm O(1) trung bình"], ["MC2", "mc2", "Khoảng O(log n + m)"], ["YC3", "yc3", "Vào, ra O(1)"], ["YC4", "yc4", "Lên đầu O(1)"], ["YC5", "yc5", "Top K O(n log K)"]];
  const tv = [["TV1", "Nguyễn Thị Ngọc Nhung", "25162089", "MC1, công cụ đo hiệu năng"], ["TV2", "Đoàn Thanh Kiều", "25162067", "MC2"], ["TV3", "Trần Hương Giang", "25162025", "YC3, tầng lưu trữ"],
    ["TV4", "Nguyễn Phước Lộc", "25162077", "YC4, ghép nối, giao diện"], ["TV5", "Hồ Ngọc Thảo Nguyên", "25162085", "YC5, khung test"]];
  return dau("Kiến trúc ba tầng", "Trang web và menu dòng lệnh dùng chung một lõi C++. Đổi giao diện không phải đổi cấu trúc dữ liệu.") + `
  <div class="tang"><section class="hong"><h2>Giao diện</h2><p>Trang web và menu dòng lệnh: nhận mã, ngày, K rồi hiển thị kết quả. Không tự tìm hay sắp xếp thay cho lõi. <code>presentation/</code></p></section>
    <div class="mui">gọi lớp ThuVien ↓ ↑ trả kết quả</div>
    <section class="mint" style="gap:0"><h2>Lõi cấu trúc dữ liệu</h2><p><code>ThuVien</code> giữ năm cấu trúc tự cài đặt đồng bộ với nhau. <code>core/</code></p>
      <div class="o">${o.map(([m, k, c]) => `<div><b>${m}</b>${CAU_TRUC[k][0]}<br><code>${c}</code></div>`).join("")}</div></section>
    <div class="mui">chỉ nạp khi mở, ghi khi lưu ↓ ↑</div>
    <section class="hong"><h2>Lưu trữ</h2><p>Ba file CSV: tài liệu, phiếu mượn, hàng chờ. Không trả lời truy vấn nào. <code>persistence/</code></p></section></div>
  <section><h2>Nhóm thực hiện</h2><div class="cuon"><table><thead><tr><th></th><th>Họ tên</th><th>MSSV</th><th>Phụ trách</th></tr></thead><tbody>${tv.map(x => `<tr>${x.map(c => `<td>${c}</td>`).join("")}</tr>`).join("")}</tbody></table></div></section>`;
}

// ----- Điều hướng -----

const TRANG = {
  "tong-quan": ["Tổng quan", "", trangTongQuan], "tra-cuu": ["Tra cứu", "MC1", trangTraCuu], "han-tra": ["Hạn trả", "MC2", trangHanTra],
  "hang-cho": ["Hàng chờ", "YC3", trangHangCho], "gan-day": ["Vừa mượn, trả", "YC4", trangGanDay], "quan-tam": ["Mượn nhiều nhất", "YC5", trangQuanTam],
  "muon-tra": ["Mượn và trả", "", trangMuonTra], "danh-muc": ["Danh mục", "", trangDanhMuc], "hieu-nang": ["Hiệu năng", "", trangHieuNang], "kien-truc": ["Kiến trúc", "", trangKienTruc],
};
$("#dieu-huong").innerHTML = Object.entries(TRANG).map(([k, x]) => `<a href="#${k}" data-trang="${k}">${x[0]}${x[1] ? `<small>${x[1]}</small>` : ""}</a>`).join("");

let luotVe = 0;
async function ve(giuCho = false) {
  const luot = ++luotVe;
  const [k, ma = ""] = location.hash.slice(1).split("/");
  const ten = TRANG[k] ? k : "tong-quan";
  let maDung = "";
  try { maDung = decodeURIComponent(ma); } catch { /* địa chỉ hỏng: coi như không có mã */ }
  document.querySelectorAll("nav a").forEach(a => a.dataset.trang === ten ? a.setAttribute("aria-current", "page") : a.removeAttribute("aria-current"));
  document.title = `${TRANG[ten][0]} - Thư viện DSA`;
  try {
    if (!TQ) await capNhatTrangThai();
    const html = await TRANG[ten][2](maDung);
    if (luot !== luotVe) return;  // đã chuyển sang trang khác trong lúc chờ
    $("#trang").innerHTML = html;
    if (!giuCho) { scrollTo(0, 0); $("#trang").focus({ preventScroll: true }); }
  } catch (e) {
    if (luot !== luotVe) return;
    $("#trang").innerHTML = `<div class="trong"><h2 style="margin:0">Không kết nối được với chương trình</h2><p>Kiểm tra cửa sổ thu_vien_web còn mở không, rồi thử lại.</p><button data-viec="thu-lai">Thử lại</button></div>`;
    console.error(e);
  }
}
const den = h => { if (location.hash === h) ve(true); else location.hash = h; };

// ----- Xử lý thao tác -----

async function thucHien(viec, tham) {
  const kq = await lam(viec, tham);
  if (kq.ok) vuaLam = { viec, kq };
  return kq;
}

const NOP = {
  "tra-cuu": f => den("#tra-cuu/" + encodeURIComponent(f.ma.trim())),
  khoang: f => { khoang.ten = ""; khoang.tu = f.tu ? tuO(f.tu) : 0; khoang.den = tuO(f.den); return ve(true); },
  muon: async f => { const kq = await thucHien("muon", f); if (kq.ok) { thanhVien = f.thanh_vien.trim(); den("#muon-tra"); } },
  "muon-nhanh": async f => { if ((await thucHien("muon", { ma: f.ma, thanh_vien: "TV00001" })).ok) await ve(true); },
  tra: async (f, nut) => { if ((await thucHien(nut, { ma: f.ma })).ok) await ve(true); },
  "thanh-vien": f => { thanhVien = f.thanh_vien.trim(); return ve(true); },
  "dat-truoc": async f => { if ((await lam("dat-truoc", f)).ok) den("#hang-cho/" + encodeURIComponent(f.ma.trim())); },
  "quan-tam": f => { K = Number(f.k); return ve(true); },
  "danh-muc": f => { dm.tim = f.tim.trim(); dm.trang = 1; return ve(true); },
  "them-tai-lieu": async f => { if ((await lam("them-tai-lieu", f)).ok) { $("#hop").close(); den("#tra-cuu/" + encodeURIComponent(f.ma.trim())); } },
};
const BAM = {
  luu: () => lam("luu"),
  "nap-lai": () => {
    $("#hop").innerHTML = `<form method="dialog"><h2 style="margin:0">Bỏ các thay đổi chưa lưu?</h2><p>Chương trình đọc lại ba file CSV. Các lượt mượn, trả, đặt trước làm từ lần lưu trước sẽ mất.</p><div class="hang"><button type="button" data-viec="nap-lai-that">Bỏ thay đổi</button><button class="phu">Giữ lại</button></div></form>`;
    $("#hop").showModal();
  },
  "nap-lai-that": async () => { $("#hop").close(); await lam("nap-lai"); vuaLam = null; await ve(true); },
  khoang: d => { khoang.ten = d.ma; return ve(true); },
  tra: async d => { if ((await thucHien("tra", { ma: d.ma })).ok) await ve(true); },
  "gia-han": async d => { if ((await thucHien("gia-han", { ma: d.ma })).ok) await ve(true); },
  "huy-dat-truoc": async d => { if ((await lam("huy-dat-truoc", { ma: d.ma, thanh_vien: d.tv })).ok) await ve(true); },
  "xem-hang": d => den("#hang-cho/" + encodeURIComponent(d.ma)),
  "tim-het-ban": async () => {
    const dau = await hoi("danh-sach", { loc: "het-ban" });
    if (!dau.tong) return bao("Hiện không có tài liệu nào hết bản.", false);
    const kq = await hoi("danh-sach", { loc: "het-ban", trang: 1 + Math.floor(Math.random() * dau.so_trang) });
    den("#hang-cho/" + encodeURIComponent(kq.ds[Math.floor(Math.random() * kq.ds.length)].ma));
  },
  loc: d => { dm.loc = d.ma; dm.trang = 1; return ve(true); },
  trang: d => { dm.trang += Number(d.ma); return ve(true); },
  "mo-them": moHopThem,
  dong: () => $("#hop").close(),
  do: async () => {
    const kq = await hoi("do");
    $("#kq-do").innerHTML = kq.loi ? `<p>${thoat(kq.loi)}</p>` : `<div class="so-sanh">${capCot(["MC1", kq.mc1, kq.mc1_quet, "Bảng băm", "Quét tuyến tính"])}${capCot([`MC2, khoảng 7 ngày`, kq.mc2, kq.mc2_quet, "Cách của nhóm", "Quét rồi sắp xếp"])}
      <p class="mo-ta">${kq.sai ? `Có ${kq.sai} kết quả khác nhau.` : "Hai cách cho kết quả giống hệt nhau trên 200 mã và 60 khoảng ngày."}</p></div>`;
  },
  "thu-lai": () => { TQ = null; return ve(); },
};

// Mỗi lúc chỉ chạy một thao tác, để bấm hai lần không thành hai lượt mượn.
let dangLam = false;
async function chay(viec) {
  if (dangLam) return;
  dangLam = true;
  try { await viec(); } catch (e) { console.error(e); bao("Không kết nối được với chương trình. Kiểm tra cửa sổ thu_vien_web còn mở không.", false); } finally { dangLam = false; }
}
document.addEventListener("submit", e => {
  const ten = e.target.dataset.nop;
  if (!ten) return;
  e.preventDefault();
  const f = Object.fromEntries(new FormData(e.target));
  chay(() => NOP[ten](f, e.submitter ? e.submitter.value : "tra"));
});
document.addEventListener("click", e => {
  if (e.target.closest(".bo-qua")) { e.preventDefault(); $("#trang").focus(); return; }
  if (e.target.closest("nav a")) $("#tin").replaceChildren();
  const nut = e.target.closest("[data-viec]"), sach = e.target.closest(".sach");
  if (nut) chay(() => BAM[nut.dataset.viec](nut.dataset));
  else if (sach) den("#tra-cuu/" + encodeURIComponent(sach.dataset.ma));
});
document.addEventListener("keydown", e => {
  if (e.key === "Enter" && e.target.classList.contains("sach")) den("#tra-cuu/" + encodeURIComponent(e.target.dataset.ma));
});
document.addEventListener("input", e => {
  if (e.target.id === "o-buoc") $("#ve-dong").innerHTML = veDong(lichSu[Number(e.target.value)]);
});
addEventListener("hashchange", () => ve());
ve();
