// Chart.js ile çizimler. Bütün veriler C motorundan gelen JSON'dan okunuyor;
// burada sadece çizim ayarları var.

import { cssColor } from './theme.js';

const charts = new Map();   // canvas -> Chart nesnesi

function destroy(canvas) {
  const old = charts.get(canvas);
  if (old) {
    old.destroy();
    charts.delete(canvas);
  }
}

function colors() {
  return {
    series: cssColor('--series'),
    text: cssColor('--text'),
    text2: cssColor('--text-2'),
    grid: cssColor('--grid'),
    axis: cssColor('--axis'),
    surface: cssColor('--surface')
  };
}

const TYPE_TEXT = { START: 'Başlangıç', REQUEST: 'İstek', BOUNDARY: 'Disk sınırı' };
const POINT_STYLE = { START: 'triangle', REQUEST: 'circle', BOUNDARY: 'rectRot' };

function baseFont() {
  Chart.defaults.font.family = getComputedStyle(document.body).fontFamily;
  Chart.defaults.font.size = 12;
}

// Kafa hareket grafiği: x = silindir, y = adım (aşağı doğru zaman akıyor).
// options.upTo: sadece ilk upTo adımı çiz (adım adım izleme için)
// options.mini: küçük grafik (karşılaştırma ve öğren sayfası)
export function drawHeadPath(canvas, result, input, options = {}) {
  destroy(canvas);
  baseFont();
  const c = colors();
  const path = result.head_path;
  const steps = result.steps;
  const lastIndex = options.upTo === undefined ? path.length - 1 : options.upTo;

  const points = [];
  for (let i = 0; i <= lastIndex; i++) {
    points.push({ x: path[i].cylinder, y: i });
  }

  const many = path.length > 60;
  const radius = options.mini ? (many ? 0 : 3) : (many ? 2 : 5);

  const chart = new Chart(canvas, {
    type: 'line',
    data: {
      datasets: [{
        data: points,
        borderColor: c.series,
        borderWidth: 2,
        pointStyle: (ctx) => POINT_STYLE[path[ctx.dataIndex].type],
        pointRadius: (ctx) => (path[ctx.dataIndex].type === 'REQUEST' ? radius : Math.max(radius, 3) + 1),
        pointHoverRadius: radius + 3,
        pointBorderWidth: 2,
        pointBackgroundColor: (ctx) => {
          const t = path[ctx.dataIndex].type;
          if (t === 'START') return c.text;
          if (t === 'BOUNDARY') return c.surface;
          return c.series;
        },
        pointBorderColor: (ctx) => (path[ctx.dataIndex].type === 'BOUNDARY' ? c.text2 : c.surface),
        clip: false,   // sınırdaki (0, max) noktalar yarım kesilmesin
        // dairesel geçiş (jump) segmentleri kesikli ve gri
        segment: {
          borderDash: (ctx) => (path[ctx.p1DataIndex].jump ? [6, 5] : undefined),
          borderColor: (ctx) => (path[ctx.p1DataIndex].jump ? c.text2 : undefined)
        }
      }]
    },
    options: {
      animation: false,
      maintainAspectRatio: false,
      interaction: { mode: 'nearest', intersect: false },
      layout: { padding: { left: 6, right: 10, bottom: 6 } },
      scales: {
        x: {
          type: 'linear',
          position: 'top',
          min: input.min_cylinder,
          max: input.max_cylinder,
          title: { display: !options.mini, text: 'Silindir numarası', color: c.text2 },
          grid: { color: c.grid },
          border: { color: c.axis },
          ticks: { color: c.text2, maxTicksLimit: options.mini ? 5 : 11 }
        },
        y: {
          reverse: true,
          min: 0,
          max: Math.max(1, path.length - 1),
          title: { display: !options.mini, text: 'Adım', color: c.text2 },
          grid: { color: c.grid },
          border: { color: c.axis },
          ticks: { color: c.text2, precision: 0, display: !options.mini, maxTicksLimit: 21 }
        }
      },
      plugins: {
        legend: { display: false },
        tooltip: {
          callbacks: {
            title: (items) => `Adım ${items[0].dataIndex}`,
            label: (item) => {
              const i = item.dataIndex;
              const p = path[i];
              let text = `${TYPE_TEXT[p.type]}: silindir ${p.cylinder}`;
              if (i > 0) text += `  (+${steps[i - 1].distance})`;
              if (p.jump) text += '  · dairesel geçiş';
              return text;
            }
          }
        }
      }
    }
  });
  charts.set(canvas, chart);
}

// Değerleri çubukların ucuna yazan küçük eklenti
const valueLabels = {
  id: 'valueLabels',
  afterDatasetsDraw(chart) {
    const { ctx } = chart;
    const meta = chart.getDatasetMeta(0);
    const values = chart.data.datasets[0].data;
    ctx.save();
    ctx.fillStyle = cssColor('--text');
    ctx.font = `600 12px ${Chart.defaults.font.family}`;
    ctx.textBaseline = 'middle';
    meta.data.forEach((bar, i) => {
      ctx.fillText(String(values[i]), bar.x + 6, bar.y);
    });
    ctx.restore();
  }
};

// Karşılaştırma: tek ölçü (toplam hareket), algoritmalar kategori ekseninde
export function drawCompareBars(canvas, results) {
  destroy(canvas);
  baseFont();
  const c = colors();
  const values = results.map((r) => r.total_head_movement);

  const chart = new Chart(canvas, {
    type: 'bar',
    data: {
      labels: results.map((r) => r.algorithm),
      datasets: [{
        data: values,
        backgroundColor: c.series,
        borderRadius: 4,
        borderSkipped: 'start',
        barThickness: 22
      }]
    },
    options: {
      indexAxis: 'y',
      animation: false,
      maintainAspectRatio: false,
      layout: { padding: { right: 48 } },
      scales: {
        x: {
          beginAtZero: true,
          grid: { color: c.grid },
          border: { color: c.axis },
          ticks: { color: c.text2 }
        },
        y: {
          grid: { display: false },
          border: { color: c.axis },
          ticks: { color: c.text, font: { weight: '600' } }
        }
      },
      plugins: {
        legend: { display: false },
        tooltip: {
          callbacks: {
            label: (item) => {
              const r = results[item.dataIndex];
              return `Toplam ${r.total_head_movement} silindir · ortalama ${formatNumber(r.average_head_movement)}`;
            }
          }
        }
      }
    },
    plugins: [valueLabels]
  });
  charts.set(canvas, chart);
}

export function formatNumber(x) {
  // 41.375 -> "41.375", 23.6666 -> "23.667", 29.5 -> "29.5"
  return Number.isInteger(x) ? String(x) : x.toFixed(3).replace(/\.?0+$/, '');
}
