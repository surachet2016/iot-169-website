/* ── Sticky nav shadow ── */
const header = document.getElementById('header');
window.addEventListener('scroll', () => {
  header.classList.toggle('scrolled', window.scrollY > 8);
}, { passive: true });

/* ── Active nav link via IntersectionObserver ── */
const sections = document.querySelectorAll('section[id]');
const navLinks = document.querySelectorAll('.nav-link');

const sectionObserver = new IntersectionObserver((entries) => {
  entries.forEach(entry => {
    if (entry.isIntersecting) {
      const id = entry.target.getAttribute('id');
      navLinks.forEach(link => {
        link.classList.toggle('active', link.getAttribute('href') === `#${id}`);
      });
    }
  });
}, { rootMargin: '-45% 0px -50% 0px', threshold: 0 });

sections.forEach(s => sectionObserver.observe(s));

/* ── Fade-in on scroll ── */
const fadeEls = document.querySelectorAll('.fade-in');
const fadeObserver = new IntersectionObserver((entries) => {
  entries.forEach(entry => {
    if (entry.isIntersecting) {
      entry.target.classList.add('visible');
      fadeObserver.unobserve(entry.target);
    }
  });
}, { threshold: 0.1 });

fadeEls.forEach(el => fadeObserver.observe(el));

/* ── Animate assessment bars ── */
const bars = document.querySelectorAll('.bar');
const barObserver = new IntersectionObserver((entries) => {
  entries.forEach(entry => {
    if (entry.isIntersecting) {
      entry.target.classList.add('animated');
      barObserver.unobserve(entry.target);
    }
  });
}, { threshold: 0.4 });

bars.forEach(bar => barObserver.observe(bar));

/* ── Lazy-load code file when details is opened ── */
async function loadCode(details) {
  const pre = details.querySelector('.code-pre');
  if (pre.dataset.loaded) return;
  pre.dataset.loaded = 'true';
  try {
    const res  = await fetch('code/' + details.dataset.file);
    const text = await res.text();
    pre.textContent = text;  // textContent escapes < > & automatically
  } catch (e) {
    pre.textContent = 'ไม่สามารถโหลดไฟล์ได้';
  }
}

/* ── Copy code to clipboard ── */
function copyCode(btn) {
  const pre = btn.closest('.code-wrap').querySelector('.code-pre');
  navigator.clipboard.writeText(pre.textContent).then(() => {
    btn.textContent = 'คัดลอกแล้ว ✓';
    btn.classList.add('copied');
    setTimeout(() => {
      btn.textContent = 'คัดลอก';
      btn.classList.remove('copied');
    }, 2000);
  });
}

/* ── Weekly Reading Content ── */
const TYPE_LABEL = { lecture: 'บรรยาย', lab: 'ปฏิบัติ', exam: 'สอบ', present: 'นำเสนอ' };
const TYPE_CLASS = { lecture: 'type-lec', lab: 'type-lab', exam: 'type-exam', present: 'type-present' };
const REF_LABEL  = { book: 'หนังสือ', article: 'บทความ', standard: 'มาตรฐาน', web: 'เว็บ', report: 'รายงาน', video: 'วิดีโอ' };

function esc(str) {
  return String(str)
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;')
    .replace(/'/g, '&#39;');
}

function safeHref(url) {
  try {
    const u = new URL(url);
    return (u.protocol === 'https:' || u.protocol === 'http:') ? esc(url) : '#';
  } catch (_) { return '#'; }
}

function renderWeek(w) {
  const tc = TYPE_CLASS[w.type] || 'type-lec';
  const weekLabel = `W${String(w.week).padStart(2, '0')}`;
  const cloHtml = w.clos.map(c => `<span class="reading-clo-pill">${esc(c)}</span>`).join('');
  const typeLabel = esc(TYPE_LABEL[w.type] || w.type);

  let bodyHtml = '';

  if (w.type === 'exam' || w.type === 'present') {
    const paras = w.overview.map(p => `<p>${esc(p)}</p>`).join('');
    const refs  = w.references.filter(r => r.citation).map(r => renderRef(r)).join('');
    bodyHtml = `<div class="reading-exam-info">${paras}${refs ? `<ul class="ref-list" style="margin-top:1rem">${refs}</ul>` : ''}</div>`;
  } else {
    const overviewHtml  = w.overview.map(p => `<p>${esc(p)}</p>`).join('');
    const conceptsHtml  = w.key_concepts.length
      ? `<dl class="concept-list">${w.key_concepts.map(c =>
          `<div><dt>${esc(c.term)}</dt><dd>${esc(c.definition)}</dd></div>`).join('')}</dl>`
      : '<p style="color:var(--text-faint);font-size:0.82rem">—</p>';
    const refsHtml = w.references.length
      ? `<ol class="ref-list">${w.references.map(r => renderRef(r)).join('')}</ol>`
      : '';
    bodyHtml = `<div class="reading-body">
      <div class="reading-overview">${overviewHtml}</div>
      <div class="reading-two-col">
        <div><p class="reading-col-title">แนวคิดสำคัญ</p>${conceptsHtml}</div>
        <div><p class="reading-col-title">แหล่งอ้างอิง</p>${refsHtml}</div>
      </div>
    </div>`;
  }

  return `<details class="reading-card ${tc}">
    <summary class="reading-summary">
      <span class="reading-week-badge">${esc(weekLabel)}</span>
      <div class="reading-head">
        <p class="reading-title">${esc(w.title)}</p>
        <div class="reading-clos">${cloHtml}</div>
      </div>
      <span class="reading-type-badge">${typeLabel}</span>
      <span class="reading-chevron">&#9654;</span>
    </summary>
    ${bodyHtml}
  </details>`;
}

function renderRef(r) {
  const label = esc(REF_LABEL[r.type] || r.type);
  const citation = esc(r.citation);
  const text = r.url
    ? `<a href="${safeHref(r.url)}" target="_blank" rel="noopener noreferrer">${citation}</a>`
    : citation;
  return `<li class="ref-item"><span class="ref-type ref-${esc(r.type)}">${label}</span><span>${text}</span></li>`;
}

async function loadReadingContent() {
  const container = document.getElementById('reading-list');
  if (!container) return;
  try {
    const res = await fetch('data/content.json');
    if (!res.ok) throw new Error('fetch failed');
    const data = await res.json();
    container.innerHTML = data.weeks.map(renderWeek).join('');
  } catch (_) {
    container.innerHTML = '<p style="color:var(--text-muted);padding:2rem 0;text-align:center">ไม่สามารถโหลดเนื้อหาได้ กรุณาเปิดไฟล์ผ่าน HTTP Server</p>';
  }
}

document.addEventListener('DOMContentLoaded', loadReadingContent);

/* ── Mobile hamburger toggle ── */
const hamburger = document.getElementById('hamburger');
const navMobile = document.getElementById('nav-mobile');
const mobileLinks = document.querySelectorAll('.nav-mobile-link');

hamburger.addEventListener('click', () => {
  navMobile.classList.toggle('open');
});

mobileLinks.forEach(link => {
  link.addEventListener('click', () => {
    navMobile.classList.remove('open');
  });
});
