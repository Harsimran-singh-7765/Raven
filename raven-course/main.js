document.addEventListener('DOMContentLoaded', () => {
    // ── 1. Progress Bar & Nav Dots ───────────────────────────────────────────
    const progressBar = document.querySelector('.progress-bar');
    const navDots = document.querySelectorAll('.nav-dot');
    const modules = document.querySelectorAll('.module');

    window.addEventListener('scroll', () => {
        const scrollTop = window.scrollY;
        const docHeight = document.documentElement.scrollHeight - window.innerHeight;
        const progress = (scrollTop / docHeight) * 100;
        if (progressBar) progressBar.style.width = `${progress}%`;

        // Update active nav dot
        let currentIdx = 0;
        modules.forEach((mod, idx) => {
            const top = mod.offsetTop - 150;
            if (scrollTop >= top) {
                currentIdx = idx;
            }
        });

        navDots.forEach((dot, idx) => {
            if (idx === currentIdx) {
                dot.classList.add('active');
            } else {
                dot.classList.remove('active');
            }
        });
    });

    navDots.forEach(dot => {
        dot.addEventListener('click', () => {
            const targetId = dot.getAttribute('data-target');
            const target = document.querySelector(targetId);
            if (target) {
                target.scrollIntoView({ behavior: 'smooth' });
            }
        });
    });

    // ── 2. Interactive Packet Flow Visualizer ─────────────────────────────────
    document.querySelectorAll('.packet-flow-container').forEach(container => {
        const stepsData = container.getAttribute('data-steps');
        if (!stepsData) return;

        let steps = [];
        try {
            steps = JSON.parse(stepsData);
        } catch (e) {
            console.error('Bad steps JSON', e);
            return;
        }

        const dot = container.querySelector('.packet-dot');
        const desc = container.querySelector('.flow-step-desc');
        const nodes = container.querySelectorAll('.node');
        const btn = container.querySelector('.btn-next-step');

        let currentStep = 0;

        function updateStep(stepIdx) {
            const step = steps[stepIdx];
            if (!step) return;

            if (dot) dot.style.left = `${step.pos}%`;
            if (desc) desc.innerHTML = `<strong>Step ${stepIdx + 1}/${steps.length}:</strong> ${step.desc}`;

            nodes.forEach(node => node.classList.remove('active'));
            if (step.activeNode) {
                const targetNode = container.querySelector(`[data-node="${step.activeNode}"]`);
                if (targetNode) targetNode.classList.add('active');
            }
        }

        if (btn) {
            btn.addEventListener('click', () => {
                currentStep = (currentStep + 1) % steps.length;
                updateStep(currentStep);
            });
        }

        updateStep(0);
    });

    // ── 3. Interactive Group Chat Simulator ──────────────────────────────────
    document.querySelectorAll('.chat-window').forEach(windowEl => {
        const chatData = windowEl.getAttribute('data-chat');
        if (!chatData) return;

        let messages = [];
        try {
            messages = JSON.parse(chatData);
        } catch (e) {
            console.error('Bad chat JSON', e);
            return;
        }

        const chatContainer = windowEl.querySelector('.chat-messages');
        const nextBtn = windowEl.querySelector('.btn-chat');
        let msgIdx = 0;

        function addMessage(msg) {
            const bubble = document.createElement('div');
            const isMe = msg.align === 'right';
            bubble.className = `chat-bubble ${isMe ? 'bubble-right' : 'bubble-left'}`;

            bubble.innerHTML = `
                <div class="bubble-sender">${msg.sender}</div>
                <div>${msg.text}</div>
            `;
            chatContainer.appendChild(bubble);
            chatContainer.scrollTop = chatContainer.scrollHeight;
        }

        if (nextBtn) {
            nextBtn.addEventListener('click', () => {
                if (msgIdx < messages.length) {
                    addMessage(messages[msgIdx]);
                    msgIdx++;
                    if (msgIdx >= messages.length) {
                        nextBtn.textContent = 'Restart Chat';
                    }
                } else {
                    chatContainer.innerHTML = '';
                    msgIdx = 0;
                    nextBtn.textContent = 'Next Message';
                    addMessage(messages[msgIdx]);
                    msgIdx++;
                }
            });
        }

        // Add initial message
        if (messages.length > 0) {
            addMessage(messages[0]);
            msgIdx = 1;
        }
    });

    // ── 4. Interactive Quiz Engine ───────────────────────────────────────────
    document.querySelectorAll('.quiz-card').forEach(card => {
        const options = card.querySelectorAll('.quiz-option');
        const feedback = card.querySelector('.quiz-feedback');

        options.forEach(opt => {
            opt.addEventListener('click', () => {
                if (card.getAttribute('data-answered') === 'true') return;

                const isCorrect = opt.getAttribute('data-correct') === 'true';
                const explanation = opt.getAttribute('data-explain') || '';

                options.forEach(o => {
                    if (o.getAttribute('data-correct') === 'true') {
                        o.classList.add('correct');
                    }
                });

                if (isCorrect) {
                    opt.classList.add('correct');
                    if (feedback) {
                        feedback.style.display = 'block';
                        feedback.style.background = '#ECFDF5';
                        feedback.style.color = '#065F46';
                        feedback.style.border = '1px solid #10B981';
                        feedback.innerHTML = `<strong>Correct!</strong> ${explanation}`;
                    }
                } else {
                    opt.classList.add('wrong');
                    if (feedback) {
                        feedback.style.display = 'block';
                        feedback.style.background = '#FEE2E2';
                        feedback.style.color = '#991B1B';
                        feedback.style.border = '1px solid #EF4444';
                        feedback.innerHTML = `<strong>Not quite.</strong> ${explanation}`;
                    }
                }

                card.setAttribute('data-answered', 'true');
            });
        });
    });
});
