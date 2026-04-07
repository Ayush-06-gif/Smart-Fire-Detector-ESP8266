/* ============================================================
   Smart Fire Detector Dashboard — Client Script
   WebSocket client, gauge rendering, trend charts, and controls
   ============================================================ */

(function () {
    'use strict';

    // ─── Configuration ──────────────────────────────────────
    const WS_RETRY_DELAY = 3000;
    const MAX_CHART_POINTS = 60;
    const MAX_ALERT_ENTRIES = 50;
    const GAUGE_ARC_LENGTH = 251; // Total dash length of the SVG arc

    // ─── State ──────────────────────────────────────────────
    let ws = null;
    let wsConnected = false;
    let smokeHistory = [];
    let tempHistory = [];
    let reconnectTimer = null;
    let lastData = null;

    // ─── DOM References ─────────────────────────────────────
    const $ = (id) => document.getElementById(id);

    const dom = {
        // Connection
        connectionBadge: $('connectionBadge'),
        connText: null,
        // Risk Banner
        riskBanner: $('riskBanner'),
        riskIcon: $('riskIcon'),
        riskLevelText: $('riskLevelText'),
        riskDescription: $('riskDescription'),
        riskScoreValue: $('riskScoreValue'),
        // Gauges
        smokeValue: $('smokeValue'),
        smokeArc: $('smokeArc'),
        smokeNeedle: $('smokeNeedle'),
        smokeRocArrow: $('smokeRocArrow'),
        smokeRocValue: $('smokeRocValue'),
        smokeRocBadge: $('smokeRocBadge'),
        tempValue: $('tempValue'),
        tempArc: $('tempArc'),
        tempNeedle: $('tempNeedle'),
        tempRocArrow: $('tempRocArrow'),
        tempRocValue: $('tempRocValue'),
        tempRocBadge: $('tempRocBadge'),
        humValue: $('humValue'),
        humArc: $('humArc'),
        humNeedle: $('humNeedle'),
        // Charts
        smokeChart: $('smokeChart'),
        tempChart: $('tempChart'),
        // Breakdown
        barSmoke: $('barSmoke'),
        barTemp: $('barTemp'),
        barSmokeRoC: $('barSmokeRoC'),
        barTempRoC: $('barTempRoC'),
        barCombined: $('barCombined'),
        scoreSmoke: $('scoreSmoke'),
        scoreTemp: $('scoreTemp'),
        scoreSmokeRoC: $('scoreSmokeRoC'),
        scoreTempRoC: $('scoreTempRoC'),
        scoreCombined: $('scoreCombined'),
        // Alerts
        alertList: $('alertList'),
        btnClearAlerts: $('btnClearAlerts'),
        // Controls
        btnTestAlarm: $('btnTestAlarm'),
        btnResetAlarm: $('btnResetAlarm'),
        // System info
        uptimeText: $('uptimeText'),
        infoIP: $('infoIP'),
        infoHeap: $('infoHeap'),
        infoClients: $('infoClients'),
        infoFirmware: $('infoFirmware'),
        footerTime: $('footerTime'),
    };

    // Get the connection text span
    dom.connText = dom.connectionBadge.querySelector('.conn-text');

    // ─── WebSocket Connection ───────────────────────────────
    function connectWebSocket() {
        const protocol = location.protocol === 'https:' ? 'wss:' : 'ws:';
        const wsUrl = protocol + '//' + location.host + '/ws';

        try {
            ws = new WebSocket(wsUrl);
        } catch (e) {
            console.error('[WS] Error creating WebSocket:', e);
            scheduleReconnect();
            return;
        }

        ws.onopen = function () {
            console.log('[WS] Connected');
            wsConnected = true;
            updateConnectionStatus(true);
            clearTimeout(reconnectTimer);
        };

        ws.onmessage = function (event) {
            try {
                const data = JSON.parse(event.data);
                handleSensorData(data);
            } catch (e) {
                console.error('[WS] Parse error:', e);
            }
        };

        ws.onclose = function () {
            console.log('[WS] Disconnected');
            wsConnected = false;
            updateConnectionStatus(false);
            scheduleReconnect();
        };

        ws.onerror = function (err) {
            console.error('[WS] Error:', err);
            ws.close();
        };
    }

    function scheduleReconnect() {
        clearTimeout(reconnectTimer);
        reconnectTimer = setTimeout(connectWebSocket, WS_RETRY_DELAY);
    }

    function updateConnectionStatus(connected) {
        dom.connectionBadge.className = 'connection-badge ' + (connected ? 'connected' : 'disconnected');
        dom.connText.textContent = connected ? 'Connected' : 'Disconnected';
    }

    // ─── Handle Incoming Data ───────────────────────────────
    function handleSensorData(data) {
        lastData = data;

        // Update gauges
        updateGauge('smoke', data.smoke, 0, 1024);
        updateGauge('temp', data.temperature, 0, 100);
        updateGauge('hum', data.humidity, 0, 100);

        // Update displayed values
        dom.smokeValue.textContent = Math.round(data.smoke);
        dom.tempValue.textContent = data.temperature.toFixed(1);
        dom.humValue.textContent = Math.round(data.humidity);

        // Update rate of change
        updateRoC('smoke', data.smokeRoC, dom.smokeRocBadge, dom.smokeRocArrow, dom.smokeRocValue);
        updateRoC('temp', data.tempRoC, dom.tempRocBadge, dom.tempRocArrow, dom.tempRocValue);

        // Update risk banner
        updateRiskBanner(data.riskLevel, data.riskScore, data.description);

        // Update risk breakdown
        if (data.scores) {
            updateBreakdown(data.scores);
        }

        // Update trend charts
        smokeHistory.push(data.smoke);
        tempHistory.push(data.temperature);
        if (smokeHistory.length > MAX_CHART_POINTS) smokeHistory.shift();
        if (tempHistory.length > MAX_CHART_POINTS) tempHistory.shift();
        drawChart(dom.smokeChart, smokeHistory, '#818cf8', 0, 1024);
        drawChart(dom.tempChart, tempHistory, '#f97316', 0, 100);

        // Update system info
        updateSystemInfo(data);

        // Add alert if risk changed
        if (data.riskLevel && data.riskLevel !== 'SAFE') {
            checkAndAddAlert(data);
        }
    }

    // ─── Gauge Update ───────────────────────────────────────
    function updateGauge(type, value, min, max) {
        const ratio = Math.max(0, Math.min(1, (value - min) / (max - min)));
        const arcOffset = GAUGE_ARC_LENGTH * (1 - ratio);
        const angle = -90 + (ratio * 180); // -90° to 90°

        const arc = dom[type + 'Arc'];
        const needle = dom[type + 'Needle'];

        if (arc) arc.setAttribute('stroke-dashoffset', arcOffset);
        if (needle) needle.setAttribute('transform', 'rotate(' + angle + ', 100, 120)');
    }

    // ─── Rate of Change Update ──────────────────────────────
    function updateRoC(type, value, badge, arrow, display) {
        if (!badge) return;
        const absVal = Math.abs(value);

        if (value > 0.5) {
            badge.className = 'roc-badge rising';
            arrow.textContent = '↑';
        } else if (value < -0.5) {
            badge.className = 'roc-badge falling';
            arrow.textContent = '↓';
        } else {
            badge.className = 'roc-badge stable';
            arrow.textContent = '→';
        }

        display.textContent = type === 'temp' ? absVal.toFixed(2) : absVal.toFixed(1);
    }

    // ─── Risk Banner Update ─────────────────────────────────
    const RISK_CONFIG = {
        SAFE: { icon: '✅', cls: 'risk-safe' },
        WARNING: { icon: '⚠️', cls: 'risk-warning' },
        DANGER: { icon: '🔥', cls: 'risk-danger' },
        CRITICAL: { icon: '🚨', cls: 'risk-critical' }
    };

    let lastRiskLevel = null;

    function updateRiskBanner(level, score, description) {
        const config = RISK_CONFIG[level] || RISK_CONFIG.SAFE;

        dom.riskBanner.className = 'risk-banner ' + config.cls;
        dom.riskIcon.textContent = config.icon;
        dom.riskLevelText.textContent = level;
        dom.riskDescription.textContent = description || '';
        dom.riskScoreValue.textContent = score;

        // Add alert on level CHANGE
        if (lastRiskLevel !== null && lastRiskLevel !== level && level !== 'SAFE') {
            addAlertEntry(level, description);
        }
        if (lastRiskLevel !== null && lastRiskLevel !== 'SAFE' && level === 'SAFE') {
            addAlertEntry('SAFE', 'System returned to safe levels');
        }
        lastRiskLevel = level;
    }

    // ─── Risk Breakdown ─────────────────────────────────────
    function updateBreakdown(scores) {
        setBar(dom.barSmoke, dom.scoreSmoke, scores.smoke, 4);
        setBar(dom.barTemp, dom.scoreTemp, scores.temp, 4);
        setBar(dom.barSmokeRoC, dom.scoreSmokeRoC, scores.smokeRoC, 3);
        setBar(dom.barTempRoC, dom.scoreTempRoC, scores.tempRoC, 3);
        setBar(dom.barCombined, dom.scoreCombined, scores.combined, 2);
    }

    function setBar(barEl, scoreEl, value, max) {
        if (!barEl || !scoreEl) return;
        const pct = Math.min(100, (value / max) * 100);
        barEl.style.width = pct + '%';
        scoreEl.textContent = value;

        // Color based on fill
        if (pct >= 75) {
            barEl.style.background = 'linear-gradient(90deg, var(--accent-orange), var(--accent-red))';
        } else if (pct >= 50) {
            barEl.style.background = 'linear-gradient(90deg, var(--accent-yellow), var(--accent-orange))';
        } else {
            barEl.style.background = 'linear-gradient(90deg, var(--accent-indigo), var(--accent-blue))';
        }
    }

    // ─── Trend Charts (Canvas) ──────────────────────────────
    function drawChart(canvas, data, color, minVal, maxVal) {
        if (!canvas || data.length < 2) return;

        const ctx = canvas.getContext('2d');
        const rect = canvas.getBoundingClientRect();
        const dpr = window.devicePixelRatio || 1;

        canvas.width = rect.width * dpr;
        canvas.height = rect.height * dpr;
        ctx.scale(dpr, dpr);

        const w = rect.width;
        const h = rect.height;
        const pad = { top: 10, right: 10, bottom: 20, left: 40 };
        const chartW = w - pad.left - pad.right;
        const chartH = h - pad.top - pad.bottom;

        // Clear
        ctx.clearRect(0, 0, w, h);

        // Compute actual range from data
        const dataMin = Math.min(minVal, Math.min(...data));
        const dataMax = Math.max(maxVal * 0.3, Math.max(...data) * 1.1);
        const range = dataMax - dataMin || 1;

        // Grid lines
        ctx.strokeStyle = 'rgba(255,255,255,0.06)';
        ctx.lineWidth = 1;
        const gridLines = 4;
        for (let i = 0; i <= gridLines; i++) {
            const y = pad.top + (chartH / gridLines) * i;
            ctx.beginPath();
            ctx.moveTo(pad.left, y);
            ctx.lineTo(w - pad.right, y);
            ctx.stroke();

            // Labels
            const val = dataMax - (range / gridLines) * i;
            ctx.fillStyle = 'rgba(255,255,255,0.3)';
            ctx.font = '10px "JetBrains Mono", monospace';
            ctx.textAlign = 'right';
            ctx.fillText(val.toFixed(0), pad.left - 5, y + 3);
        }

        // Data line
        ctx.beginPath();
        const stepX = chartW / (MAX_CHART_POINTS - 1);
        const startIdx = MAX_CHART_POINTS - data.length;

        for (let i = 0; i < data.length; i++) {
            const x = pad.left + (startIdx + i) * stepX;
            const y = pad.top + chartH - ((data[i] - dataMin) / range) * chartH;
            if (i === 0) ctx.moveTo(x, y);
            else ctx.lineTo(x, y);
        }

        ctx.strokeStyle = color;
        ctx.lineWidth = 2;
        ctx.lineJoin = 'round';
        ctx.lineCap = 'round';
        ctx.stroke();

        // Gradient fill under line
        const gradient = ctx.createLinearGradient(0, pad.top, 0, pad.top + chartH);
        gradient.addColorStop(0, color.replace(')', ',0.25)').replace('rgb', 'rgba'));
        gradient.addColorStop(1, color.replace(')', ',0.0)').replace('rgb', 'rgba'));

        // Use hex-to-rgba for our colors
        const fillColor = hexToRgba(color, 0.15);
        const fillColorEnd = hexToRgba(color, 0.0);
        const grad = ctx.createLinearGradient(0, pad.top, 0, pad.top + chartH);
        grad.addColorStop(0, fillColor);
        grad.addColorStop(1, fillColorEnd);

        // Complete the fill path
        const lastX = pad.left + (startIdx + data.length - 1) * stepX;
        const firstX = pad.left + startIdx * stepX;
        ctx.lineTo(lastX, pad.top + chartH);
        ctx.lineTo(firstX, pad.top + chartH);
        ctx.closePath();
        ctx.fillStyle = grad;
        ctx.fill();

        // Current value dot
        if (data.length > 0) {
            const lastVal = data[data.length - 1];
            const dotX = pad.left + (startIdx + data.length - 1) * stepX;
            const dotY = pad.top + chartH - ((lastVal - dataMin) / range) * chartH;

            ctx.beginPath();
            ctx.arc(dotX, dotY, 4, 0, Math.PI * 2);
            ctx.fillStyle = color;
            ctx.fill();
            ctx.beginPath();
            ctx.arc(dotX, dotY, 6, 0, Math.PI * 2);
            ctx.strokeStyle = color;
            ctx.lineWidth = 1.5;
            ctx.stroke();
        }
    }

    function hexToRgba(hex, alpha) {
        const r = parseInt(hex.slice(1, 3), 16);
        const g = parseInt(hex.slice(3, 5), 16);
        const b = parseInt(hex.slice(5, 7), 16);
        return 'rgba(' + r + ',' + g + ',' + b + ',' + alpha + ')';
    }

    // ─── Alert Log ──────────────────────────────────────────
    let alertEntries = [];

    function addAlertEntry(level, message) {
        const now = new Date();
        const timeStr = now.toLocaleTimeString('en-US', { hour12: false });

        const entry = { level, message, time: timeStr };
        alertEntries.unshift(entry);
        if (alertEntries.length > MAX_ALERT_ENTRIES) alertEntries.pop();

        renderAlerts();
    }

    function checkAndAddAlert(data) {
        // This is called every update but addAlertEntry is only called on level changes
        // (handled in updateRiskBanner). This function is a hook for future per-update alerts.
    }

    function renderAlerts() {
        if (alertEntries.length === 0) {
            dom.alertList.innerHTML = '<div class="alert-empty">No alerts yet — system monitoring active</div>';
            return;
        }

        let html = '';
        for (const entry of alertEntries) {
            const cls = 'alert-' + entry.level.toLowerCase();
            const icon = (RISK_CONFIG[entry.level] || RISK_CONFIG.SAFE).icon;
            html += '<div class="alert-entry ' + cls + '">' +
                '<span class="alert-time">' + entry.time + '</span>' +
                '<span class="alert-msg">' + icon + ' ' + escapeHtml(entry.message) + '</span>' +
                '</div>';
        }
        dom.alertList.innerHTML = html;
    }

    function escapeHtml(str) {
        const div = document.createElement('div');
        div.textContent = str;
        return div.innerHTML;
    }

    // ─── System Info ────────────────────────────────────────
    function updateSystemInfo(data) {
        // Uptime
        if (data.uptime !== undefined) {
            dom.uptimeText.textContent = formatUptime(data.uptime);
        }

        // Heap
        if (data.heap !== undefined) {
            dom.infoHeap.textContent = (data.heap / 1024).toFixed(1) + ' KB';
        }

        // Clients
        if (data.clients !== undefined) {
            dom.infoClients.textContent = data.clients;
        }

        // Footer time
        dom.footerTime.textContent = new Date().toLocaleString();
    }

    function formatUptime(seconds) {
        const h = Math.floor(seconds / 3600);
        const m = Math.floor((seconds % 3600) / 60);
        const s = seconds % 60;
        return pad(h) + ':' + pad(m) + ':' + pad(s);
    }

    function pad(n) {
        return n < 10 ? '0' + n : '' + n;
    }

    // ─── Control Buttons ────────────────────────────────────
    function setupControls() {
        dom.btnTestAlarm.addEventListener('click', function () {
            this.disabled = true;
            this.style.opacity = '0.5';
            fetch('/api/test-alarm', { method: 'POST' })
                .then(function (r) { return r.json(); })
                .then(function (data) {
                    console.log('[CTRL] Test alarm:', data);
                    addAlertEntry('WARNING', 'Test alarm triggered from dashboard');
                })
                .catch(function (err) { console.error('[CTRL] Error:', err); })
                .finally(function () {
                    setTimeout(function () {
                        dom.btnTestAlarm.disabled = false;
                        dom.btnTestAlarm.style.opacity = '1';
                    }, 3000);
                });
        });

        dom.btnResetAlarm.addEventListener('click', function () {
            fetch('/api/reset', { method: 'POST' })
                .then(function (r) { return r.json(); })
                .then(function (data) {
                    console.log('[CTRL] Reset:', data);
                    addAlertEntry('SAFE', 'Alarm silenced from dashboard');
                })
                .catch(function (err) { console.error('[CTRL] Error:', err); });
        });

        dom.btnClearAlerts.addEventListener('click', function () {
            alertEntries = [];
            renderAlerts();
            fetch('/api/alerts/clear', { method: 'POST' }).catch(function () { });
        });
    }

    // ─── Initial Fetch (for IP, firmware info) ──────────────
    function fetchInitialStatus() {
        fetch('/api/status')
            .then(function (r) { return r.json(); })
            .then(function (data) {
                if (data.ip) dom.infoIP.textContent = data.ip;
                if (data.firmware) dom.infoFirmware.textContent = 'v' + data.firmware;
                if (data.uptime) dom.uptimeText.textContent = formatUptime(data.uptime);
            })
            .catch(function (err) {
                console.log('[INIT] Status fetch failed (normal if not on ESP):', err);
            });
    }

    // ─── Demo Mode (for standalone browser testing) ─────────
    function isDemoMode() {
        return location.hostname === '' ||
            location.hostname === 'localhost' ||
            location.hostname === '127.0.0.1' ||
            location.protocol === 'file:';
    }

    function startDemoMode() {
        console.log('[DEMO] Running in demo/simulation mode');
        updateConnectionStatus(true);
        dom.connText.textContent = 'Demo Mode';
        dom.infoIP.textContent = '192.168.1.100';
        dom.infoFirmware.textContent = 'v1.0.0 (Demo)';

        let tick = 0;
        setInterval(function () {
            tick++;
            const baseSmoke = 150 + Math.sin(tick * 0.05) * 80;
            const spike = tick > 30 && tick < 50 ? (tick - 30) * 20 : 0;
            const smoke = Math.max(0, Math.min(1024, baseSmoke + spike + (Math.random() - 0.5) * 30));

            const baseTemp = 26 + Math.sin(tick * 0.03) * 5;
            const tempSpike = tick > 35 && tick < 50 ? (tick - 35) * 2 : 0;
            const temperature = baseTemp + tempSpike + (Math.random() - 0.5) * 2;

            const humidity = 55 + Math.sin(tick * 0.02) * 10 + (Math.random() - 0.5) * 5;

            const smokeRoC = spike > 0 ? 15 + Math.random() * 5 : (Math.random() - 0.5) * 3;
            const tempRoC = tempSpike > 0 ? 1.5 + Math.random() * 0.5 : (Math.random() - 0.5) * 0.3;

            // Simple risk scoring for demo
            let score = 0;
            if (smoke >= 500) score += 4; else if (smoke >= 350) score += 2;
            if (temperature >= 60) score += 4; else if (temperature >= 45) score += 2;
            if (smokeRoC >= 15) score += 3; else if (smokeRoC >= 5) score += 1;
            if (tempRoC >= 1.5) score += 3; else if (tempRoC >= 0.5) score += 1;
            if (smoke >= 350 && temperature >= 45) score += 2;

            let riskLevel = 'SAFE';
            if (score >= 9) riskLevel = 'CRITICAL';
            else if (score >= 6) riskLevel = 'DANGER';
            else if (score >= 3) riskLevel = 'WARNING';

            const descriptions = {
                SAFE: 'All clear — no threats detected',
                WARNING: 'Caution — elevated readings detected',
                DANGER: 'DANGER — high fire risk detected!',
                CRITICAL: 'CRITICAL — immediate fire threat!'
            };

            handleSensorData({
                smoke: smoke,
                smokeRaw: smoke + (Math.random() - 0.5) * 20,
                temperature: parseFloat(temperature.toFixed(1)),
                humidity: Math.round(humidity),
                smokeRoC: parseFloat(smokeRoC.toFixed(1)),
                tempRoC: parseFloat(tempRoC.toFixed(2)),
                riskLevel: riskLevel,
                riskScore: score,
                description: descriptions[riskLevel],
                scores: {
                    smoke: smoke >= 500 ? 4 : smoke >= 350 ? 2 : 0,
                    temp: temperature >= 60 ? 4 : temperature >= 45 ? 2 : 0,
                    smokeRoC: smokeRoC >= 15 ? 3 : smokeRoC >= 5 ? 1 : 0,
                    tempRoC: tempRoC >= 1.5 ? 3 : tempRoC >= 0.5 ? 1 : 0,
                    combined: (smoke >= 350 && temperature >= 45) ? 2 : 0
                },
                uptime: tick * 2,
                heap: 35000 + Math.floor(Math.random() * 3000),
                clients: 1
            });
        }, 2000);
    }

    // ─── Window Resize Handler for Charts ───────────────────
    function handleResize() {
        if (smokeHistory.length > 1) {
            drawChart(dom.smokeChart, smokeHistory, '#818cf8', 0, 1024);
        }
        if (tempHistory.length > 1) {
            drawChart(dom.tempChart, tempHistory, '#f97316', 0, 100);
        }
    }

    // ─── Initialize ─────────────────────────────────────────
    function init() {
        setupControls();

        if (isDemoMode()) {
            startDemoMode();
        } else {
            fetchInitialStatus();
            connectWebSocket();
        }

        window.addEventListener('resize', handleResize);

        // Update footer time every second
        setInterval(function () {
            dom.footerTime.textContent = new Date().toLocaleString();
        }, 1000);
    }

    // Start when DOM is ready
    if (document.readyState === 'loading') {
        document.addEventListener('DOMContentLoaded', init);
    } else {
        init();
    }
})();
