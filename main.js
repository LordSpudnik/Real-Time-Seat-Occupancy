/* ─────────────────────────────────────────
   LIVE CLOCK
───────────────────────────────────────── */
function updateClock() {
  const el = document.getElementById("dashboard-clock");
  if (!el) return;
  const now = new Date();
  const opts = {
    day: "2-digit",
    month: "short",
    hour: "2-digit",
    minute: "2-digit",
    second: "2-digit",
    hour12: true,
  };
  el.textContent = now.toLocaleString("en-GB", opts);
}
updateClock();
setInterval(updateClock, 1000);

/* ─────────────────────────────────────────
   PAGE NAVIGATION
───────────────────────────────────────── */
let currentPage = "dashboard";

function switchPage(name) {
  if (name === currentPage) return;

  const pageIds = { dashboard: "page-dashboard", zone: "page-zone" };
  const navIds = { dashboard: "nav-dashboard", zone: "nav-zone" };
  const mobIds = { dashboard: "mob-dashboard", zone: "mob-zone" };

  const oldEl = document.getElementById(pageIds[currentPage]);
  if (oldEl) oldEl.classList.remove("visible");

  setTimeout(function () {
    if (oldEl) oldEl.classList.remove("active");

    const newEl = document.getElementById(pageIds[name]);
    if (newEl) {
      newEl.classList.add("active");
      requestAnimationFrame(function () {
        newEl.classList.add("visible");
      });
    }
  }, 220);

  Object.keys(navIds).forEach(function (k) {
    const btn = document.getElementById(navIds[k]);
    if (btn) btn.classList.toggle("active", k === name);
  });

  Object.keys(mobIds).forEach(function (k) {
    const btn = document.getElementById(mobIds[k]);
    if (btn) btn.classList.toggle("active", k === name);
  });

  currentPage = name;
}

/* ─────────────────────────────────────────
   DISMISS ALERT
───────────────────────────────────────── */
function dismissAlert() {
  const banner = document.getElementById("alert-banner");
  if (banner) {
    banner.style.transition = "opacity .2s ease, max-height .3s ease";
    banner.style.opacity = "0";
    banner.style.overflow = "hidden";
    banner.style.maxHeight = banner.offsetHeight + "px";
    requestAnimationFrame(function () {
      banner.style.maxHeight = "0";
      banner.style.padding = "0";
    });
    setTimeout(function () {
      banner.remove();
    }, 320);
  }
}

/* ─────────────────────────────────────────
   INITIAL FADE-IN
───────────────────────────────────────── */
window.addEventListener('DOMContentLoaded', () => {
    requestAnimationFrame(function () {
        const initial = document.getElementById("page-dashboard");
        if (initial) initial.classList.add("visible");
    });
});

/* ─────────────────────────────────────────
   🔥 FIREBASE + SEAT LOGIC
───────────────────────────────────────── */

// Initialize Firebase
if (!firebase.apps.length) {
    firebase.initializeApp(firebaseConfig);
}
const db = firebase.database();

// Helper to count seats that aren't A1-A4
function getStaticOccupied() {
  let count = 0;
  const allSeats = document.querySelectorAll(".seat");
  allSeats.forEach(seat => {
    const id = seat.id;
    if (["A1", "A2", "A3", "A4"].includes(id)) return;
    if (seat.classList.contains("occupied")) count++;
  });
  return count;
}

db.ref("seats").on("value", snapshot => {
  const data = snapshot.val();
  if (!data) return;

  const allSeatsElements = document.querySelectorAll(".seat");
  const totalSeatsCount = allSeatsElements.length;
  let dynamicOccupied = 0;

  // Update dynamic seats A1-A4
  ["A1", "A2", "A3", "A4"].forEach(id => {
    const seatEl = document.getElementById(id);
    if (!seatEl) return;

    const state = data[id]?.state;
    seatEl.classList.remove("available", "occupied");

    if (state == 1) {
      seatEl.classList.add("occupied");
      dynamicOccupied++;
    } else {
      seatEl.classList.add("available");
    }
  });

  const staticOccupied = getStaticOccupied();
  const totalOccupied = staticOccupied + dynamicOccupied;
  const totalAvailable = totalSeatsCount - totalOccupied;
  const percent = Math.round((totalOccupied / totalSeatsCount) * 100);

  // ✅ UPDATE UI ELEMENTS
  const occEl = document.getElementById("occupied-count");
  const availEl = document.getElementById("available-count");
  const pctEl = document.getElementById("occupancy-percent");

  if (occEl) occEl.textContent = totalOccupied;
  if (availEl) availEl.textContent = totalAvailable;
  if (pctEl) pctEl.textContent = percent + "%";

  // ✅ ALERT LOGIC
  const alertBanner = document.getElementById("alert-banner");
  if (alertBanner) {
    alertBanner.style.display = (percent > 85) ? "block" : "none";
  }

  console.log("Update Success:", { totalOccupied, percent });
});
