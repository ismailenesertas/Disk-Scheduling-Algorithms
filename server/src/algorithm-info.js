// GET /api/algorithms için sabit bilgiler (hesaplama yok, sadece açıklama)

module.exports = [
  {
    id: 'FCFS',
    name: 'First Come First Served',
    summary: 'İstekler geliş sırasıyla işlenir. Adil ama kafa çok gidip gelir.',
    usesDirection: false,
    time: 'O(n)',
    space: 'O(n)'
  },
  {
    id: 'SSTF',
    name: 'Shortest Seek Time First',
    summary: 'Her adımda kafaya en yakın istek seçilir. Hareket azalır ama uzaktaki istekler aç kalabilir (starvation).',
    usesDirection: false,
    time: 'O(n²)',
    space: 'O(n)'
  },
  {
    id: 'SCAN',
    name: 'SCAN (Asansör)',
    summary: 'Kafa bir yönde ilerler, karşı tarafta istek varsa disk sınırına kadar gidip geri döner.',
    usesDirection: true,
    time: 'O(n log n)',
    space: 'O(n)'
  },
  {
    id: 'C-SCAN',
    name: 'Circular SCAN',
    summary: 'İstekler tek yönde işlenir. Sınıra ulaşınca diğer uca atlanır ve aynı yönde devam edilir.',
    usesDirection: true,
    time: 'O(n log n)',
    space: 'O(n)'
  },
  {
    id: 'LOOK',
    name: 'LOOK',
    summary: 'SCAN gibi ama disk sınırına gitmez, o yöndeki son istekte döner.',
    usesDirection: true,
    time: 'O(n log n)',
    space: 'O(n)'
  },
  {
    id: 'C-LOOK',
    name: 'Circular LOOK',
    summary: 'C-SCAN gibi tek yönlü ama sınıra gitmez; son istekten diğer taraftaki en uç isteğe atlar.',
    usesDirection: true,
    time: 'O(n log n)',
    space: 'O(n)'
  }
];
