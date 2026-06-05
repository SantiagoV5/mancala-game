/**
 * app.js — Mancala Kalah (6,4) Frontend
 * =======================================
 * Lógica completa del juego + integración con el backend IA.
 *
 * Índices del tablero (array de 14):
 *   0-5  : hoyos de Sur (izq → der)
 *   6    : kalaha de Sur
 *   7-12 : hoyos de Norte (izq → der)
 *   13   : kalaha de Norte
 *
 * Sentido de siembra: antihorario → índices crecientes, circular (0..13→0)
 */

'use strict';

// ─── CONFIGURACIÓN ────────────────────────────────────────────────────────────
const BACKEND_URL = 'http://localhost:8000';
const SEED_DOT_THRESHOLD = 12; // si hay más semillas que esto, solo mostramos el número

// ─── CONSTANTES DEL JUEGO ────────────────────────────────────────────────────
const SOUTH_PITS   = [0, 1, 2, 3, 4, 5];
const NORTH_PITS   = [7, 8, 9, 10, 11, 12];
const SOUTH_STORE  = 6;
const NORTH_STORE  = 13;

// Kalaha del oponente a SALTAR durante la siembra
const OPPONENT_STORE = { south: NORTH_STORE, north: SOUTH_STORE };

// Para calcular el hoyo opuesto en capturas: opuesto(i) = 12 - i
// (válido solo para hoyos 0-5 y 7-12)

// ─── MODELO DEL JUEGO ────────────────────────────────────────────────────────

class MancalaGame {
  /**
   * Crea o clona un estado del juego.
   * @param {number[] | null} board  Array de 14 enteros; null = estado inicial
   * @param {'south'|'north'}  turn  Quién mueve primero
   */
  constructor(board = null, turn = 'south') {
    // Estado inicial: 4 semillas en cada hoyo, kalahas vacías
    this.board = board ? [...board] : [4,4,4,4,4,4,0, 4,4,4,4,4,4,0];
    this.turn  = turn;
  }

  /** Devuelve los índices de hoyos con semillas para el lado indicado. */
  getLegalMoves(side) {
    const pits = side === 'south' ? SOUTH_PITS : NORTH_PITS;
    return pits.filter(i => this.board[i] > 0);
  }

  /**
   * Aplica un movimiento al tablero (IN-PLACE).
   * @param {number} pitIndex  Índice del hoyo elegido (0-5 para Sur, 7-12 para Norte)
   * @param {'south'|'north'} side
   * @returns {{ extraTurn: boolean, capture: boolean, nextTurn: 'south'|'north' }}
   */
  applyMove(pitIndex, side) {
    const board = this.board;
    const myStore    = side === 'south' ? SOUTH_STORE : NORTH_STORE;
    const skipStore  = OPPONENT_STORE[side]; // kalaha del rival: la saltamos
    const myPits     = side === 'south' ? SOUTH_PITS : NORTH_PITS;

    // Recoge las semillas del hoyo
    let seeds = board[pitIndex];
    board[pitIndex] = 0;

    // Siembra en sentido antihorario (índices crecientes, circular)
    let current = pitIndex;
    let lastIndex = -1;

    while (seeds > 0) {
      current = (current + 1) % 14; // siguiente posición circular

      // Saltar la kalaha del oponente
      if (current === skipStore) continue;

      board[current]++;
      seeds--;
      lastIndex = current;
    }

    // ¿Turno extra? La última semilla cayó en la kalaha propia
    const extraTurn = (lastIndex === myStore);

    // ¿Captura? La última semilla cayó en un hoyo propio que estaba vacío
    // (tras depositar la semilla ahora tiene exactamente 1) y el hoyo opuesto tiene semillas
    let capture = false;
    if (!extraTurn && myPits.includes(lastIndex)) {
      const oppositeIndex = 12 - lastIndex;
      if (board[lastIndex] === 1 && board[oppositeIndex] > 0) {
        // Capturar ambos hoyos
        board[myStore] += board[lastIndex] + board[oppositeIndex];
        board[lastIndex]    = 0;
        board[oppositeIndex] = 0;
        capture = true;
      }
    }

    // Verificar fin de juego y recoger semillas si aplica
    const over = this._checkAndCollect();

    // Determinar quién mueve ahora
    const nextTurn = (extraTurn && !over) ? side : (side === 'south' ? 'north' : 'south');
    this.turn = nextTurn;

    return { extraTurn, capture, nextTurn, gameOver: over };
  }

  /**
   * Comprueba si el juego terminó. Si es así, recoge las semillas restantes.
   * @returns {boolean}
   */
  _checkAndCollect() {
    const southEmpty = SOUTH_PITS.every(i => this.board[i] === 0);
    const northEmpty = NORTH_PITS.every(i => this.board[i] === 0);

    if (southEmpty || northEmpty) {
      // Recoger todas las semillas del lado que aún tiene
      SOUTH_PITS.forEach(i => { this.board[SOUTH_STORE] += this.board[i]; this.board[i] = 0; });
      NORTH_PITS.forEach(i => { this.board[NORTH_STORE] += this.board[i]; this.board[i] = 0; });
      return true;
    }
    return false;
  }

  /** Retorna true si el juego ha terminado. */
  isGameOver() {
    return SOUTH_PITS.every(i => this.board[i] === 0) ||
           NORTH_PITS.every(i => this.board[i] === 0);
  }

  /** Diferencia de semillas: positivo = ventaja Sur, negativo = ventaja Norte */
  getScore() {
    return this.board[SOUTH_STORE] - this.board[NORTH_STORE];
  }

  /** Devuelve el ganador: 'south', 'north' o 'draw' */
  getWinner() {
    const s = this.board[SOUTH_STORE];
    const n = this.board[NORTH_STORE];
    if (s > n) return 'south';
    if (n > s) return 'north';
    return 'draw';
  }

  /** Copia del array de tablero como enteros, listo para enviar al backend */
  getBoardArray() { return [...this.board]; }
}

// ─── ESTADO DE LA UI ─────────────────────────────────────────────────────────

let game         = null;      // instancia actual de MancalaGame
let humanSide    = 'south';   // 'south' | 'north'
let aiSide       = 'north';   // el opuesto
let gameActive   = false;     // false mientras el juego no ha iniciado o ya terminó
let lastAIMoveIndex = null;   // para resaltar la última jugada de la IA
let retryCallback = null;     // función a llamar al presionar "Reintentar"

// ─── ELEMENTOS DEL DOM ───────────────────────────────────────────────────────

const $turnText    = document.getElementById('turn-text');
const $turnSpinner = document.getElementById('turn-spinner');
const $depthInput  = document.getElementById('depth-input');
const $threadsInput= document.getElementById('threads-input');
const $btnNewGame  = document.getElementById('btn-new-game');
const $btnSouth    = document.getElementById('btn-south');
const $btnNorth    = document.getElementById('btn-north');
const $southTag    = document.getElementById('south-tag');
const $northTag    = document.getElementById('north-tag');
const $goOverlay   = document.getElementById('game-over-overlay');
const $goTitle     = document.getElementById('go-title');
const $goDetail    = document.getElementById('go-detail');
const $goIcon      = document.getElementById('go-icon');
const $goNewGame   = document.getElementById('go-new-game');
const $errOverlay  = document.getElementById('error-overlay');
const $errDetail   = document.getElementById('error-detail');
const $btnRetry    = document.getElementById('btn-retry');

// ─── INICIALIZACIÓN ──────────────────────────────────────────────────────────

document.addEventListener('DOMContentLoaded', () => {
  initEventListeners();
  startNewGame();
});

function initEventListeners() {
  $btnNewGame.addEventListener('click', startNewGame);
  $goNewGame.addEventListener('click', () => { $goOverlay.classList.add('hidden'); startNewGame(); });
  $btnRetry.addEventListener('click', () => {
    $errOverlay.classList.add('hidden');
    if (retryCallback) retryCallback();
  });

  // Selector de lado
  $btnSouth.addEventListener('click', () => selectSide('south'));
  $btnNorth.addEventListener('click', () => selectSide('north'));

  // Clicks en los hoyos del tablero
  document.querySelectorAll('.pit').forEach(el => {
    el.addEventListener('click', onPitClick);
  });
}

// ─── GESTIÓN DE PARTIDA ──────────────────────────────────────────────────────

function selectSide(side) {
  humanSide = side;
  aiSide    = side === 'south' ? 'north' : 'south';
  $btnSouth.classList.toggle('active', side === 'south');
  $btnNorth.classList.toggle('active', side === 'north');
  startNewGame();
}

function startNewGame() {
  game = new MancalaGame();
  gameActive = true;
  lastAIMoveIndex = null;

  // Etiquetas de jugador
  $southTag.textContent = humanSide === 'south' ? '(Tú)' : '(IA)';
  $northTag.textContent = humanSide === 'north' ? '(Tú)' : '(IA)';

  // Controles: habilitarlos al inicio de partida
  $depthInput.disabled  = false;
  $threadsInput.disabled = false;

  clearHighlights();
  updateView();

  // Si la IA mueve primero (humano es Norte, IA es Sur → turno inicial es Sur)
  // El turno inicial siempre empieza en 'south'
  game.turn = 'south';

  if (aiSide === 'south') {
    // IA mueve primero
    setTurnIndicator('ai');
    setTimeout(() => requestAIMove(), 400);
  } else {
    setTurnIndicator('human');
  }
}

// ─── MANEJO DE CLICKS EN HOYOS ───────────────────────────────────────────────

function onPitClick(e) {
  if (!gameActive) return;
  if (game.turn !== humanSide) return;

  const pitEl = e.currentTarget;
  const index = parseInt(pitEl.dataset.index, 10);

  // Verificar que es un hoyo del humano y tiene semillas
  const legalMoves = game.getLegalMoves(humanSide);
  if (!legalMoves.includes(index)) return;

  // Deshabilitar inputs durante la partida
  $depthInput.disabled  = true;
  $threadsInput.disabled = true;

  executeHumanMove(index);
}

function executeHumanMove(pitIndex) {
  clearHighlights();

  const result = game.applyMove(pitIndex, humanSide);
  updateView();
  highlightPit(pitIndex, 'last-moved');

  if (result.capture) {
    // Efecto visual de captura
    const oppIndex = 12 - pitIndex;
    setTimeout(() => highlightPit(oppIndex, 'captured'), 100);
  }

  if (result.gameOver || game.isGameOver()) {
    endGame();
    return;
  }

  if (result.extraTurn) {
    // El humano juega otra vez
    setTurnIndicator('human-extra');
    return;
  }

  // Turno de la IA
  setTurnIndicator('ai');
  setTimeout(() => requestAIMove(), 300);
}

// ─── COMUNICACIÓN CON EL BACKEND IA ─────────────────────────────────────────

async function requestAIMove() {
  if (!gameActive) return;

  const depth   = parseInt($depthInput.value, 10)   || 8;
  const threads = parseInt($threadsInput.value, 10) || 2;
  const sideNum = aiSide === 'south' ? 0 : 1;

  const payload = {
    board:   game.getBoardArray(),
    side:    sideNum,
    depth,
    threads,
  };

  setTurnIndicator('ai-thinking');

  try {
    const response = await fetch(`${BACKEND_URL}/move`, {
      method:  'POST',
      headers: { 'Content-Type': 'application/json' },
      body:    JSON.stringify(payload),
    });

    if (!response.ok) {
      throw new Error(`HTTP ${response.status}: ${response.statusText}`);
    }

    const data = await response.json();
    handleAIResponse(data);

  } catch (err) {
    showError(`Error al comunicarse con el motor: ${err.message}`, () => requestAIMove());
  }
}

function handleAIResponse(data) {
  if (!gameActive) return;

  const { move, evaluation, elapsed_ms, stats, threads_used } = data;

  // Actualizar estadísticas
  updateStats({ move, evaluation, elapsed_ms, stats, threads_used });

  // Aplicar el movimiento al tablero local
  clearHighlights();
  lastAIMoveIndex = move;

  const result = game.applyMove(move, aiSide);
  updateView();
  highlightPit(move, 'last-moved');

  if (result.capture) {
    const oppIndex = 12 - move;
    setTimeout(() => highlightPit(oppIndex, 'captured'), 100);
  }

  if (result.gameOver || game.isGameOver()) {
    endGame();
    return;
  }

  if (result.extraTurn) {
    // La IA obtiene turno extra; pide otro movimiento automáticamente
    setTurnIndicator('ai-extra');
    setTimeout(() => requestAIMove(), 600);
    return;
  }

  // Turno del humano
  setTurnIndicator('human');
}

// ─── FIN DE JUEGO ────────────────────────────────────────────────────────────

function endGame() {
  gameActive = false;
  updateView();
  setTurnIndicator('gameover');

  // Pequeña espera para que se vea el último movimiento antes del overlay
  setTimeout(() => {
    const winner = game.getWinner();
    const sSeed  = game.board[SOUTH_STORE];
    const nSeed  = game.board[NORTH_STORE];

    if (winner === 'draw') {
      $goIcon.textContent  = '🤝';
      $goTitle.textContent = '¡Empate!';
      $goDetail.textContent = `Sur: ${sSeed} — Norte: ${nSeed}`;
    } else {
      const winnerIsHuman = winner === humanSide;
      $goIcon.textContent  = winnerIsHuman ? '🏆' : '🤖';
      $goTitle.textContent = winnerIsHuman ? '¡Ganaste!' : 'La IA gana';
      const winSide = winner === 'south' ? 'Sur' : 'Norte';
      $goDetail.textContent = `${winSide} gana con ${winner === 'south' ? sSeed : nSeed} semillas`;
    }

    $goOverlay.classList.remove('hidden');
  }, 700);
}

// ─── ACTUALIZACIÓN DE LA VISTA ───────────────────────────────────────────────

/** Sincroniza la vista completa con el estado del tablero. */
function updateView() {
  const board = game.board;

  // Hoyos individuales
  for (const index of [...SOUTH_PITS, ...NORTH_PITS]) {
    const el    = document.getElementById(`pit-${index}`);
    const inner = el.querySelector('.pit-inner');
    const count = el.querySelector('.seed-count');
    const seeds = el.querySelector('.seeds-display');

    updateSeedDisplay(inner, count, seeds, board[index]);

    // Hoyos clicables: solo los del humano en su turno, con semillas
    const isHumanPit = humanSide === 'south' ? SOUTH_PITS.includes(index) : NORTH_PITS.includes(index);
    const clickable  = gameActive && game.turn === humanSide && isHumanPit && board[index] > 0;

    el.classList.toggle('clickable', clickable);
  }

  // Kalahas
  updateSeedDisplay(
    document.querySelector('.south-kalaha .kalaha-inner'),
    document.getElementById('ks-count'),
    document.getElementById('ks-seeds'),
    board[SOUTH_STORE]
  );
  updateSeedDisplay(
    document.querySelector('.north-kalaha .kalaha-inner'),
    document.getElementById('kn-count'),
    document.getElementById('kn-seeds'),
    board[NORTH_STORE]
  );
}

/**
 * Actualiza un contenedor de semillas.
 * Si hay pocas semillas, muestra bolitas; si hay muchas, solo el número.
 */
function updateSeedDisplay(inner, countEl, seedsEl, value) {
  const prev = parseInt(countEl.textContent, 10) || 0;

  countEl.textContent = value;
  if (prev !== value) {
    // Animar el cambio de número
    countEl.classList.remove('updated');
    void countEl.offsetWidth; // force reflow
    countEl.classList.add('updated');
  }

  // Decidir entre bolitas o solo número
  if (value > SEED_DOT_THRESHOLD) {
    inner.classList.add('many-seeds');
    seedsEl.innerHTML = '';
  } else {
    inner.classList.remove('many-seeds');
    // Renderizar bolitas con delay escalonado para animación
    seedsEl.innerHTML = '';
    for (let i = 0; i < value; i++) {
      const dot = document.createElement('div');
      dot.className = 'seed-dot';
      dot.style.animationDelay = `${i * 20}ms`;
      seedsEl.appendChild(dot);
    }
  }
}

// ─── HIGHLIGHTS ──────────────────────────────────────────────────────────────

function clearHighlights() {
  document.querySelectorAll('.pit, .kalaha').forEach(el => {
    el.classList.remove('last-moved', 'captured', 'active-turn-side');
  });
}

function highlightPit(index, cssClass) {
  const el = index === SOUTH_STORE ? document.querySelector('.south-kalaha')
           : index === NORTH_STORE ? document.querySelector('.north-kalaha')
           : document.getElementById(`pit-${index}`);
  if (el) el.classList.add(cssClass);
}

// ─── INDICADOR DE TURNO ──────────────────────────────────────────────────────

function setTurnIndicator(state) {
  const states = {
    'human':       { text: 'Tu turno',               spinner: false },
    'human-extra': { text: '¡Turno extra! Mueve otra vez', spinner: false },
    'ai':          { text: 'Turno de la IA…',        spinner: true  },
    'ai-thinking': { text: 'Calculando movimiento…', spinner: true  },
    'ai-extra':    { text: 'La IA tiene turno extra…', spinner: true },
    'gameover':    { text: 'Partida finalizada',      spinner: false },
  };

  const s = states[state] || { text: state, spinner: false };
  $turnText.textContent = s.text;
  $turnSpinner.classList.toggle('hidden', !s.spinner);
}

// ─── ESTADÍSTICAS ────────────────────────────────────────────────────────────

function updateStats({ move, evaluation, elapsed_ms, stats, threads_used }) {
  const sideLabel = aiSide === 'south' ? `S${move + 1}` : `N${move - 6}`;

  const fields = {
    'stat-move':    sideLabel,
    'stat-eval':    evaluation,
    'stat-time':    `${elapsed_ms} ms`,
    'stat-nodes':   formatNum(stats?.nodes),
    'stat-prunes':  formatNum(stats?.prunes),
    'stat-threads': threads_used,
  };

  for (const [id, val] of Object.entries(fields)) {
    const el = document.getElementById(id);
    el.textContent = val ?? '—';
    // Parpadeo para indicar actualización
    const card = el.closest('.stat-card');
    card.classList.remove('updated');
    void card.offsetWidth;
    card.classList.add('updated');
  }
}

function formatNum(n) {
  if (n == null) return '—';
  if (n >= 1_000_000) return `${(n / 1_000_000).toFixed(1)}M`;
  if (n >= 1_000)     return `${(n / 1_000).toFixed(1)}k`;
  return String(n);
}

// ─── MANEJO DE ERRORES ────────────────────────────────────────────────────────

function showError(message, retry) {
  $errDetail.textContent = message;
  retryCallback = retry;
  $errOverlay.classList.remove('hidden');
  setTurnIndicator('gameover');
}
