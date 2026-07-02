/* ═══════════════════════════════════════════════════════════════════════════
   Huffman Compression Engine — JavaScript Implementation
   Full port of the C++ engine with web UI, tree visualization, and analytics
   ═══════════════════════════════════════════════════════════════════════════ */

// ─────────────────────────────────────────────────────────────────────────────
// 1. HUFFMAN ENGINE CORE
// ─────────────────────────────────────────────────────────────────────────────

/** MinHeap priority queue for greedy Huffman tree construction */
class MinHeap {
    constructor() {
        this.heap = [];
    }

    size() { return this.heap.length; }

    push(node) {
        this.heap.push(node);
        this._bubbleUp(this.heap.length - 1);
    }

    pop() {
        if (this.heap.length === 0) return null;
        const top = this.heap[0];
        const last = this.heap.pop();
        if (this.heap.length > 0) {
            this.heap[0] = last;
            this._sinkDown(0);
        }
        return top;
    }

    _bubbleUp(i) {
        while (i > 0) {
            const parent = Math.floor((i - 1) / 2);
            if (this.heap[parent].freq <= this.heap[i].freq) break;
            [this.heap[parent], this.heap[i]] = [this.heap[i], this.heap[parent]];
            i = parent;
        }
    }

    _sinkDown(i) {
        const n = this.heap.length;
        while (true) {
            let smallest = i;
            const left = 2 * i + 1;
            const right = 2 * i + 2;
            if (left < n && this.heap[left].freq < this.heap[smallest].freq) smallest = left;
            if (right < n && this.heap[right].freq < this.heap[smallest].freq) smallest = right;
            if (smallest === i) break;
            [this.heap[smallest], this.heap[i]] = [this.heap[i], this.heap[smallest]];
            i = smallest;
        }
    }
}

/** Huffman Tree Node */
class HuffmanNode {
    constructor(char, freq, left = null, right = null) {
        this.char = char;       // null for internal nodes
        this.freq = freq;
        this.left = left;
        this.right = right;
    }

    isLeaf() {
        return this.left === null && this.right === null;
    }
}

/** Frequency Analyzer — computes character distributions and Shannon entropy */
class FrequencyAnalyzer {
    static analyze(data) {
        const frequencies = new Map();
        for (let i = 0; i < data.length; i++) {
            const ch = data[i];
            frequencies.set(ch, (frequencies.get(ch) || 0) + 1);
        }

        const totalBytes = data.length;
        const uniqueSymbols = frequencies.size;
        const shannonEntropy = FrequencyAnalyzer.computeEntropy(frequencies, totalBytes);

        // Sorted distribution (descending)
        const distribution = [];
        for (const [ch, count] of frequencies) {
            distribution.push({ char: ch, count, probability: count / totalBytes });
        }
        distribution.sort((a, b) => b.count - a.count);

        return { frequencies, totalBytes, uniqueSymbols, shannonEntropy, distribution };
    }

    static computeEntropy(frequencies, total) {
        if (total === 0) return 0;
        let entropy = 0;
        for (const [, count] of frequencies) {
            if (count === 0) continue;
            const p = count / total;
            entropy -= p * Math.log2(p);
        }
        return entropy;
    }
}

/** Huffman Tree — greedy O(n log n) min-heap construction and code generation */
class HuffmanTree {
    constructor() {
        this.root = null;
    }

    build(frequencies) {
        if (frequencies.size === 0) {
            this.root = null;
            return;
        }

        const minHeap = new MinHeap();
        for (const [char, freq] of frequencies) {
            minHeap.push(new HuffmanNode(char, freq));
        }

        // Greedy algorithm: merge two lowest-frequency nodes until one tree remains
        while (minHeap.size() > 1) {
            const left = minHeap.pop();
            const right = minHeap.pop();
            const parent = new HuffmanNode(null, left.freq + right.freq, left, right);
            minHeap.push(parent);
        }

        this.root = minHeap.pop();
    }

    generateCodes() {
        const codes = new Map();
        if (!this.root) return codes;

        if (this.root.isLeaf()) {
            codes.set(this.root.char, '0');
            return codes;
        }

        this._generateCodesHelper(this.root, '', codes);
        return codes;
    }

    _generateCodesHelper(node, code, codes) {
        if (!node) return;
        if (node.isLeaf()) {
            codes.set(node.char, code);
            return;
        }
        this._generateCodesHelper(node.left, code + '0', codes);
        this._generateCodesHelper(node.right, code + '1', codes);
    }

    averageCodeLength(frequencies) {
        const codes = this.generateCodes();
        if (codes.size === 0) return 0;

        let total = 0;
        for (const [, count] of frequencies) total += count;
        if (total === 0) return 0;

        let weightedSum = 0;
        for (const [char, code] of codes) {
            const freq = frequencies.get(char) || 0;
            weightedSum += (freq / total) * code.length;
        }
        return weightedSum;
    }
}

/** Compression Engine — orchestrates full compress/decompress pipeline */
class CompressionEngine {
    compress(inputText) {
        const data = inputText;
        const originalSize = new TextEncoder().encode(inputText).length;

        // Frequency analysis
        const freqData = FrequencyAnalyzer.analyze(data);

        // Build Huffman tree
        const tree = new HuffmanTree();
        tree.build(freqData.frequencies);

        // Generate codes
        const codes = tree.generateCodes();
        const avgCodeLength = tree.averageCodeLength(freqData.frequencies);

        // Encode data
        let encoded = '';
        for (let i = 0; i < data.length; i++) {
            encoded += codes.get(data[i]);
        }

        // Simulated compressed size (bits / 8 + header overhead)
        const headerBits = this._estimateTreeSize(tree.root);
        const dataBits = encoded.length;
        const totalBits = headerBits + dataBits + 13 * 8; // 13 bytes header
        const compressedSize = Math.ceil(totalBits / 8);

        const stats = {
            originalSize,
            compressedSize,
            compressionRatio: originalSize > 0 ? compressedSize / originalSize : 0,
            spaceSavings: originalSize > 0 ? 1 - (compressedSize / originalSize) : 0,
            shannonEntropy: freqData.shannonEntropy,
            averageCodeLength: avgCodeLength,
            theoreticalMin: (freqData.shannonEntropy * data.length) / 8,
            uniqueSymbols: freqData.uniqueSymbols,
        };

        return {
            stats,
            tree,
            codes,
            freqData,
            encoded,
            originalText: inputText,
        };
    }

    decompress(encoded, codes, originalLength) {
        // Build reverse lookup
        const reverseMap = new Map();
        for (const [char, code] of codes) {
            reverseMap.set(code, char);
        }

        let decoded = '';
        let buffer = '';
        let decodedCount = 0;

        for (let i = 0; i < encoded.length && decodedCount < originalLength; i++) {
            buffer += encoded[i];
            if (reverseMap.has(buffer)) {
                decoded += reverseMap.get(buffer);
                buffer = '';
                decodedCount++;
            }
        }

        return decoded;
    }

    _estimateTreeSize(node) {
        if (!node) return 0;
        if (node.isLeaf()) return 9; // 1 marker + 8 bits for character
        return 1 + this._estimateTreeSize(node.left) + this._estimateTreeSize(node.right);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// 2. PARTICLE BACKGROUND
// ─────────────────────────────────────────────────────────────────────────────

function initParticles() {
    const canvas = document.getElementById('particles-canvas');
    const ctx = canvas.getContext('2d');
    let particles = [];
    let animationId;

    function resize() {
        canvas.width = window.innerWidth;
        canvas.height = window.innerHeight;
    }

    function createParticles() {
        particles = [];
        const count = Math.floor((canvas.width * canvas.height) / 15000);
        for (let i = 0; i < count; i++) {
            particles.push({
                x: Math.random() * canvas.width,
                y: Math.random() * canvas.height,
                vx: (Math.random() - 0.5) * 0.3,
                vy: (Math.random() - 0.5) * 0.3,
                size: Math.random() * 2 + 0.5,
                opacity: Math.random() * 0.3 + 0.1,
            });
        }
    }

    function animate() {
        ctx.clearRect(0, 0, canvas.width, canvas.height);

        for (const p of particles) {
            p.x += p.vx;
            p.y += p.vy;

            if (p.x < 0) p.x = canvas.width;
            if (p.x > canvas.width) p.x = 0;
            if (p.y < 0) p.y = canvas.height;
            if (p.y > canvas.height) p.y = 0;

            ctx.beginPath();
            ctx.arc(p.x, p.y, p.size, 0, Math.PI * 2);
            ctx.fillStyle = `rgba(99, 102, 241, ${p.opacity})`;
            ctx.fill();
        }

        // Draw connections
        for (let i = 0; i < particles.length; i++) {
            for (let j = i + 1; j < particles.length; j++) {
                const dx = particles[i].x - particles[j].x;
                const dy = particles[i].y - particles[j].y;
                const dist = Math.sqrt(dx * dx + dy * dy);
                if (dist < 120) {
                    ctx.beginPath();
                    ctx.moveTo(particles[i].x, particles[i].y);
                    ctx.lineTo(particles[j].x, particles[j].y);
                    ctx.strokeStyle = `rgba(99, 102, 241, ${0.06 * (1 - dist / 120)})`;
                    ctx.lineWidth = 0.5;
                    ctx.stroke();
                }
            }
        }

        animationId = requestAnimationFrame(animate);
    }

    resize();
    createParticles();
    animate();

    window.addEventListener('resize', () => {
        resize();
        createParticles();
    });
}

// ─────────────────────────────────────────────────────────────────────────────
// 3. FREQUENCY CHART RENDERER
// ─────────────────────────────────────────────────────────────────────────────

function renderFrequencyChart(distribution) {
    const canvas = document.getElementById('freq-chart');
    const ctx = canvas.getContext('2d');
    const dpr = window.devicePixelRatio || 1;
    const rect = canvas.getBoundingClientRect();

    canvas.width = rect.width * dpr;
    canvas.height = rect.height * dpr;
    ctx.scale(dpr, dpr);

    const width = rect.width;
    const height = rect.height;
    const padding = { top: 10, right: 15, bottom: 40, left: 10 };
    const chartW = width - padding.left - padding.right;
    const chartH = height - padding.top - padding.bottom;

    // Show top N characters
    const maxBars = Math.min(distribution.length, 25);
    const data = distribution.slice(0, maxBars);

    if (data.length === 0) return;

    const maxProb = data[0].probability;
    const barGap = 3;
    const barWidth = Math.max(4, (chartW - barGap * (data.length - 1)) / data.length);

    // Gradient colors
    const gradColors = [
        [99, 102, 241],   // indigo
        [139, 92, 246],   // violet
        [168, 85, 247],   // purple
        [217, 70, 239],   // fuchsia
        [236, 72, 153],   // pink
    ];

    ctx.clearRect(0, 0, width, height);

    for (let i = 0; i < data.length; i++) {
        const barH = (data[i].probability / maxProb) * chartH;
        const x = padding.left + i * (barWidth + barGap);
        const y = padding.top + chartH - barH;

        // Gradient for each bar
        const colorIdx = Math.floor((i / data.length) * (gradColors.length - 1));
        const t = (i / data.length) * (gradColors.length - 1) - colorIdx;
        const c1 = gradColors[colorIdx];
        const c2 = gradColors[Math.min(colorIdx + 1, gradColors.length - 1)];
        const r = Math.round(c1[0] + (c2[0] - c1[0]) * t);
        const g = Math.round(c1[1] + (c2[1] - c1[1]) * t);
        const b = Math.round(c1[2] + (c2[2] - c1[2]) * t);

        // Bar with rounded top
        const radius = Math.min(barWidth / 2, 4);
        ctx.beginPath();
        ctx.moveTo(x, y + barH);
        ctx.lineTo(x, y + radius);
        ctx.quadraticCurveTo(x, y, x + radius, y);
        ctx.lineTo(x + barWidth - radius, y);
        ctx.quadraticCurveTo(x + barWidth, y, x + barWidth, y + radius);
        ctx.lineTo(x + barWidth, y + barH);
        ctx.closePath();

        const grad = ctx.createLinearGradient(x, y, x, y + barH);
        grad.addColorStop(0, `rgba(${r}, ${g}, ${b}, 0.9)`);
        grad.addColorStop(1, `rgba(${r}, ${g}, ${b}, 0.4)`);
        ctx.fillStyle = grad;
        ctx.fill();

        // Label
        const label = formatChar(data[i].char);
        ctx.fillStyle = '#9494b0';
        ctx.font = `${Math.min(10, barWidth - 1)}px 'JetBrains Mono', monospace`;
        ctx.textAlign = 'center';
        ctx.fillText(label, x + barWidth / 2, padding.top + chartH + 16);

        // Percentage on top
        if (barWidth > 14) {
            ctx.fillStyle = '#f0f0f5';
            ctx.font = '9px Inter, sans-serif';
            ctx.fillText((data[i].probability * 100).toFixed(1) + '%', x + barWidth / 2, y - 4);
        }
    }
}

function formatChar(ch) {
    if (ch === ' ') return '␣';
    if (ch === '\n') return '↵';
    if (ch === '\r') return 'CR';
    if (ch === '\t') return '→';
    const code = ch.charCodeAt(0);
    if (code < 33 || code > 126) return '0x' + code.toString(16).toUpperCase().padStart(2, '0');
    return ch;
}

// ─────────────────────────────────────────────────────────────────────────────
// 4. HUFFMAN TREE VISUALIZER
// ─────────────────────────────────────────────────────────────────────────────

let treeZoom = 1;
let treePanX = 0;
let treePanY = 0;

function renderTree(tree) {
    const canvas = document.getElementById('tree-canvas');
    const ctx = canvas.getContext('2d');
    const container = document.getElementById('tree-container');
    const dpr = window.devicePixelRatio || 1;
    const rect = container.getBoundingClientRect();

    canvas.width = rect.width * dpr;
    canvas.height = rect.height * dpr;
    ctx.scale(dpr, dpr);

    const width = rect.width;
    const height = rect.height;

    if (!tree || !tree.root) return;

    ctx.clearRect(0, 0, width, height);
    ctx.save();

    // Apply zoom and pan
    ctx.translate(width / 2 + treePanX, 20 + treePanY);
    ctx.scale(treeZoom, treeZoom);

    // Calculate tree dimensions
    const treeDepth = getTreeDepth(tree.root);
    const levelHeight = Math.min(40, (height - 50) / Math.max(treeDepth, 1));
    const leafCount = countLeaves(tree.root);
    const baseSpread = Math.max(width * 0.4, leafCount * 14);

    drawNode(ctx, tree.root, 0, 0, baseSpread / 2, levelHeight, 0);

    ctx.restore();
}

function drawNode(ctx, node, x, y, spread, levelH, depth) {
    if (!node) return;

    const nodeRadius = 14;
    const maxDepthColor = 8;
    const t = Math.min(depth / maxDepthColor, 1);

    // Draw connections first
    if (node.left) {
        const childX = x - spread;
        const childY = y + levelH;
        ctx.beginPath();
        ctx.moveTo(x, y + nodeRadius);
        ctx.lineTo(childX, childY - nodeRadius);
        ctx.strokeStyle = `rgba(99, 102, 241, ${0.5 - t * 0.2})`;
        ctx.lineWidth = 1.5;
        ctx.stroke();

        // Edge label "0"
        const midX = (x + childX) / 2 - 8;
        const midY = (y + childY) / 2;
        ctx.fillStyle = '#6366f1';
        ctx.font = '10px JetBrains Mono, monospace';
        ctx.textAlign = 'center';
        ctx.fillText('0', midX, midY);
    }
    if (node.right) {
        const childX = x + spread;
        const childY = y + levelH;
        ctx.beginPath();
        ctx.moveTo(x, y + nodeRadius);
        ctx.lineTo(childX, childY - nodeRadius);
        ctx.strokeStyle = `rgba(168, 85, 247, ${0.5 - t * 0.2})`;
        ctx.lineWidth = 1.5;
        ctx.stroke();

        const midX = (x + childX) / 2 + 8;
        const midY = (y + childY) / 2;
        ctx.fillStyle = '#a855f7';
        ctx.font = '10px JetBrains Mono, monospace';
        ctx.textAlign = 'center';
        ctx.fillText('1', midX, midY);
    }

    // Draw node circle
    ctx.beginPath();
    ctx.arc(x, y, nodeRadius, 0, Math.PI * 2);

    if (node.isLeaf()) {
        // Leaf — gradient fill
        const grad = ctx.createRadialGradient(x, y, 0, x, y, nodeRadius);
        grad.addColorStop(0, 'rgba(99, 102, 241, 0.6)');
        grad.addColorStop(1, 'rgba(99, 102, 241, 0.2)');
        ctx.fillStyle = grad;
        ctx.fill();
        ctx.strokeStyle = '#6366f1';
        ctx.lineWidth = 1.5;
        ctx.stroke();

        // Character label
        const label = formatChar(node.char);
        ctx.fillStyle = '#f0f0f5';
        ctx.font = 'bold 10px JetBrains Mono, monospace';
        ctx.textAlign = 'center';
        ctx.textBaseline = 'middle';
        ctx.fillText(label, x, y);
    } else {
        // Internal node
        ctx.fillStyle = 'rgba(22, 22, 35, 0.8)';
        ctx.fill();
        ctx.strokeStyle = `rgba(99, 102, 241, ${0.3 - t * 0.1})`;
        ctx.lineWidth = 1;
        ctx.stroke();

        // Frequency label
        ctx.fillStyle = '#5e5e7a';
        ctx.font = '8px JetBrains Mono, monospace';
        ctx.textAlign = 'center';
        ctx.textBaseline = 'middle';
        ctx.fillText(node.freq, x, y);
    }

    // Recurse
    const childSpread = spread * 0.52;
    if (node.left) drawNode(ctx, node.left, x - spread, y + levelH, childSpread, levelH, depth + 1);
    if (node.right) drawNode(ctx, node.right, x + spread, y + levelH, childSpread, levelH, depth + 1);
}

function getTreeDepth(node) {
    if (!node) return 0;
    return 1 + Math.max(getTreeDepth(node.left), getTreeDepth(node.right));
}

function countLeaves(node) {
    if (!node) return 0;
    if (node.isLeaf()) return 1;
    return countLeaves(node.left) + countLeaves(node.right);
}

// ─────────────────────────────────────────────────────────────────────────────
// 5. UI CONTROLLER
// ─────────────────────────────────────────────────────────────────────────────

document.addEventListener('DOMContentLoaded', () => {
    initParticles();

    const engine = new CompressionEngine();
    let currentMode = 'compress';
    let currentResult = null;
    let loadedFileText = null;

    // ── DOM References ───────────────────────────────────────────────────
    const tabBtns = document.querySelectorAll('.tab-btn');
    const textInputArea = document.getElementById('text-input-area');
    const fileInputArea = document.getElementById('file-input-area');
    const textInput = document.getElementById('text-input');
    const fileInput = document.getElementById('file-input');
    const dropZone = document.getElementById('drop-zone');
    const fileInfo = document.getElementById('file-info');
    const fileNameEl = document.getElementById('file-name');
    const fileSizeEl = document.getElementById('file-size');
    const fileRemoveBtn = document.getElementById('file-remove');
    const btnTextInput = document.getElementById('btn-text-input');
    const btnFileInput = document.getElementById('btn-file-input');
    const actionBtn = document.getElementById('action-btn');
    const btnText = actionBtn.querySelector('.btn-text');
    const btnLoader = document.getElementById('btn-loader');
    const charCountValue = document.getElementById('char-count-value');
    const resultsSection = document.getElementById('results-section');

    // ── Tab Switching ────────────────────────────────────────────────────
    tabBtns.forEach(btn => {
        btn.addEventListener('click', () => {
            tabBtns.forEach(b => b.classList.remove('active'));
            btn.classList.add('active');
            currentMode = btn.dataset.mode;

            const labels = { compress: 'Compress', decompress: 'Decompress', analyze: 'Analyze' };
            btnText.textContent = labels[currentMode];

            // Update placeholder
            if (currentMode === 'decompress') {
                textInput.placeholder = 'Paste the binary-encoded string to decompress...\n\n(Use the compress feature first to get an encoded string)';
            } else {
                textInput.placeholder = 'Paste or type your text here to compress...\n\nThe quick brown fox jumps over the lazy dog. Huffman coding assigns shorter codes to frequent characters.';
            }
        });
    });

    // ── Input Toggle ─────────────────────────────────────────────────────
    btnTextInput.addEventListener('click', () => {
        btnTextInput.classList.add('active');
        btnFileInput.classList.remove('active');
        textInputArea.classList.remove('hidden');
        fileInputArea.classList.add('hidden');
        loadedFileText = null;
    });

    btnFileInput.addEventListener('click', () => {
        btnFileInput.classList.add('active');
        btnTextInput.classList.remove('active');
        fileInputArea.classList.remove('hidden');
        textInputArea.classList.add('hidden');
    });

    // ── Char Count ───────────────────────────────────────────────────────
    textInput.addEventListener('input', () => {
        charCountValue.textContent = textInput.value.length.toLocaleString();
    });

    // ── File Drop Zone ───────────────────────────────────────────────────
    dropZone.addEventListener('click', () => fileInput.click());

    dropZone.addEventListener('dragover', (e) => {
        e.preventDefault();
        dropZone.classList.add('drag-over');
    });

    dropZone.addEventListener('dragleave', () => {
        dropZone.classList.remove('drag-over');
    });

    dropZone.addEventListener('drop', (e) => {
        e.preventDefault();
        dropZone.classList.remove('drag-over');
        if (e.dataTransfer.files.length > 0) {
            handleFile(e.dataTransfer.files[0]);
        }
    });

    fileInput.addEventListener('change', () => {
        if (fileInput.files.length > 0) {
            handleFile(fileInput.files[0]);
        }
    });

    fileRemoveBtn.addEventListener('click', () => {
        loadedFileText = null;
        fileInfo.classList.add('hidden');
        dropZone.classList.remove('hidden');
        fileInput.value = '';
    });

    function handleFile(file) {
        const reader = new FileReader();
        reader.onload = (e) => {
            loadedFileText = e.target.result;
            fileNameEl.textContent = file.name;
            fileSizeEl.textContent = formatBytes(file.size);
            fileInfo.classList.remove('hidden');
            dropZone.classList.add('hidden');
        };
        reader.readAsText(file);
    }

    // ── Action Button ────────────────────────────────────────────────────
    actionBtn.addEventListener('click', () => {
        const inputText = loadedFileText || textInput.value;
        if (!inputText || inputText.trim().length === 0) {
            shakeButton();
            return;
        }

        // Show loading state
        btnText.classList.add('hidden');
        btnLoader.classList.remove('hidden');

        // Simulate processing delay for visual effect
        setTimeout(() => {
            try {
                if (currentMode === 'compress' || currentMode === 'analyze') {
                    currentResult = engine.compress(inputText);
                    displayResults(currentResult);
                } else if (currentMode === 'decompress') {
                    if (currentResult && currentResult.encoded) {
                        const decoded = engine.decompress(
                            currentResult.encoded,
                            currentResult.codes,
                            currentResult.originalText.length
                        );
                        displayDecompressResults(decoded, currentResult);
                    } else {
                        // Try to re-compress and decompress for demo
                        currentResult = engine.compress(inputText);
                        const decoded = engine.decompress(
                            currentResult.encoded,
                            currentResult.codes,
                            currentResult.originalText.length
                        );
                        displayDecompressResults(decoded, currentResult);
                    }
                }
            } catch (err) {
                console.error('Compression error:', err);
            }

            btnText.classList.remove('hidden');
            btnLoader.classList.add('hidden');
        }, 400);
    });

    function shakeButton() {
        actionBtn.style.animation = 'shake 0.4s ease';
        setTimeout(() => { actionBtn.style.animation = ''; }, 400);
    }

    // ── Display Results ──────────────────────────────────────────────────
    function displayResults(result) {
        resultsSection.classList.remove('hidden');

        // Stats
        document.getElementById('stat-original').textContent = formatBytes(result.stats.originalSize);
        document.getElementById('stat-compressed').textContent = formatBytes(result.stats.compressedSize);
        document.getElementById('stat-savings').textContent = (result.stats.spaceSavings * 100).toFixed(1) + '%';
        document.getElementById('stat-entropy').textContent = result.stats.shannonEntropy.toFixed(4) + ' b/s';
        document.getElementById('stat-avg-code').textContent = result.stats.averageCodeLength.toFixed(4) + ' b/s';
        document.getElementById('stat-symbols').textContent = result.stats.uniqueSymbols;

        // Ratio bar animation
        const savingsPercent = Math.max(0, Math.min(100, result.stats.spaceSavings * 100));
        const ratioFill = document.getElementById('ratio-bar-fill');
        const ratioLabel = document.getElementById('ratio-bar-label');
        const ratioDesc = document.getElementById('ratio-description');

        setTimeout(() => {
            ratioFill.style.width = savingsPercent + '%';
            ratioLabel.textContent = savingsPercent.toFixed(1) + '% saved';
        }, 100);

        if (savingsPercent >= 50) {
            ratioDesc.textContent = 'Excellent compression';
            ratioFill.style.background = 'linear-gradient(90deg, #6366f1, #34d399)';
        } else if (savingsPercent >= 30) {
            ratioDesc.textContent = 'Good compression';
            ratioFill.style.background = 'linear-gradient(90deg, #6366f1, #a855f7)';
        } else if (savingsPercent >= 10) {
            ratioDesc.textContent = 'Moderate compression';
            ratioFill.style.background = 'linear-gradient(90deg, #6366f1, #fbbf24)';
        } else {
            ratioDesc.textContent = 'Minimal compression';
            ratioFill.style.background = 'linear-gradient(90deg, #6366f1, #ef4444)';
        }

        // Charts
        renderFrequencyChart(result.freqData.distribution);
        treeZoom = 1;
        treePanX = 0;
        treePanY = 0;
        renderTree(result.tree);

        // Code table
        populateCodeTable(result);

        // Output
        const outputText = document.getElementById('output-text');
        outputText.value = result.encoded;

        // Show download section
        document.getElementById('download-section').classList.remove('hidden');

        // Show integrity badge for compress mode
        const badge = document.getElementById('integrity-badge');
        if (currentMode === 'compress') {
            // Verify roundtrip
            const decoded = engine.decompress(result.encoded, result.codes, result.originalText.length);
            if (decoded === result.originalText) {
                badge.classList.remove('hidden');
            } else {
                badge.classList.add('hidden');
            }
        } else {
            badge.classList.add('hidden');
        }

        // Scroll to results
        resultsSection.scrollIntoView({ behavior: 'smooth', block: 'start' });
    }

    function displayDecompressResults(decoded, result) {
        resultsSection.classList.remove('hidden');

        document.getElementById('stat-original').textContent = formatBytes(result.stats.originalSize);
        document.getElementById('stat-compressed').textContent = formatBytes(result.stats.compressedSize);
        document.getElementById('stat-savings').textContent = (result.stats.spaceSavings * 100).toFixed(1) + '%';
        document.getElementById('stat-entropy').textContent = result.stats.shannonEntropy.toFixed(4) + ' b/s';
        document.getElementById('stat-avg-code').textContent = result.stats.averageCodeLength.toFixed(4) + ' b/s';
        document.getElementById('stat-symbols').textContent = result.stats.uniqueSymbols;

        const ratioFill = document.getElementById('ratio-bar-fill');
        const savingsPercent = Math.max(0, Math.min(100, result.stats.spaceSavings * 100));
        setTimeout(() => { ratioFill.style.width = savingsPercent + '%'; }, 100);

        renderFrequencyChart(result.freqData.distribution);
        renderTree(result.tree);
        populateCodeTable(result);

        const outputText = document.getElementById('output-text');
        outputText.value = decoded;

        document.getElementById('download-section').classList.remove('hidden');

        const badge = document.getElementById('integrity-badge');
        if (decoded === result.originalText) {
            badge.classList.remove('hidden');
        } else {
            badge.classList.add('hidden');
        }

        resultsSection.scrollIntoView({ behavior: 'smooth', block: 'start' });
    }

    function populateCodeTable(result) {
        const tbody = document.getElementById('code-table-body');
        tbody.innerHTML = '';

        const sorted = [...result.freqData.distribution];
        for (const entry of sorted) {
            const code = result.codes.get(entry.char) || '';
            const row = document.createElement('tr');
            row.innerHTML = `
                <td class="symbol-cell">${escapeHTML(formatChar(entry.char))}</td>
                <td>${entry.count.toLocaleString()}</td>
                <td class="prob-cell">${(entry.probability * 100).toFixed(2)}%</td>
                <td class="code-cell">${code}</td>
                <td>${code.length}</td>
            `;
            tbody.appendChild(row);
        }
    }

    // ── Tree Controls ────────────────────────────────────────────────────
    document.getElementById('tree-zoom-in').addEventListener('click', () => {
        treeZoom = Math.min(treeZoom * 1.3, 5);
        if (currentResult) renderTree(currentResult.tree);
    });

    document.getElementById('tree-zoom-out').addEventListener('click', () => {
        treeZoom = Math.max(treeZoom / 1.3, 0.2);
        if (currentResult) renderTree(currentResult.tree);
    });

    document.getElementById('tree-reset').addEventListener('click', () => {
        treeZoom = 1;
        treePanX = 0;
        treePanY = 0;
        if (currentResult) renderTree(currentResult.tree);
    });

    // Tree panning with mouse drag
    const treeContainer = document.getElementById('tree-container');
    let isDragging = false;
    let dragStartX, dragStartY;

    treeContainer.addEventListener('mousedown', (e) => {
        isDragging = true;
        dragStartX = e.clientX - treePanX;
        dragStartY = e.clientY - treePanY;
        treeContainer.style.cursor = 'grabbing';
    });

    window.addEventListener('mousemove', (e) => {
        if (!isDragging) return;
        treePanX = e.clientX - dragStartX;
        treePanY = e.clientY - dragStartY;
        if (currentResult) renderTree(currentResult.tree);
    });

    window.addEventListener('mouseup', () => {
        isDragging = false;
        treeContainer.style.cursor = 'grab';
    });

    // ── Download / Copy ──────────────────────────────────────────────────
    document.getElementById('download-btn').addEventListener('click', () => {
        const output = document.getElementById('output-text').value;
        const blob = new Blob([output], { type: 'text/plain' });
        const url = URL.createObjectURL(blob);
        const a = document.createElement('a');
        a.href = url;
        a.download = currentMode === 'decompress' ? 'decompressed.txt' : 'compressed.bin';
        a.click();
        URL.revokeObjectURL(url);
    });

    document.getElementById('copy-btn').addEventListener('click', () => {
        const output = document.getElementById('output-text').value;
        navigator.clipboard.writeText(output).then(() => {
            const btn = document.getElementById('copy-btn');
            const origHTML = btn.innerHTML;
            btn.innerHTML = '<svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><polyline points="20 6 9 17 4 12"/></svg> Copied!';
            btn.style.color = '#34d399';
            setTimeout(() => {
                btn.innerHTML = origHTML;
                btn.style.color = '';
            }, 2000);
        });
    });

    // ── Window Resize ────────────────────────────────────────────────────
    window.addEventListener('resize', () => {
        if (currentResult) {
            renderFrequencyChart(currentResult.freqData.distribution);
            renderTree(currentResult.tree);
        }
    });
});

// ─────────────────────────────────────────────────────────────────────────────
// 6. UTILITIES
// ─────────────────────────────────────────────────────────────────────────────

function formatBytes(bytes) {
    if (bytes === 0) return '0 B';
    const units = ['B', 'KB', 'MB', 'GB'];
    const i = Math.floor(Math.log(bytes) / Math.log(1024));
    const val = bytes / Math.pow(1024, i);
    return val.toFixed(i === 0 ? 0 : 1) + ' ' + units[i];
}

function escapeHTML(str) {
    const div = document.createElement('div');
    div.textContent = str;
    return div.innerHTML;
}

// Shake animation keyframes (injected via JS)
const shakeStyle = document.createElement('style');
shakeStyle.textContent = `
@keyframes shake {
    0%, 100% { transform: translateX(0); }
    20% { transform: translateX(-6px); }
    40% { transform: translateX(6px); }
    60% { transform: translateX(-4px); }
    80% { transform: translateX(4px); }
}
`;
document.head.appendChild(shakeStyle);
