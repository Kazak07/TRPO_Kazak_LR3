const byId = id => document.getElementById(id);
const form = byId('form');
async function calculate(event) {
    event.preventDefault();
    const text = byId('n').value.trim();
    const body = /^-?(0|[1-9]\d*)(\.\d+)?$/.test(text)
        ? '{"n":' + text + '}' : JSON.stringify({n: text});
    byId('send').disabled = true;
    byId('request').textContent = body;
    try {
        const response = await fetch('/api/v1/factorial', {
            method: 'POST', headers: {'Content-Type': 'application/json'}, body
        });
        const answer = await response.json();
        byId('status').textContent = 'HTTP ' + response.status;
        byId('reply').textContent = JSON.stringify(answer);
        byId('panel').classList.toggle('error', !response.ok);
        byId('result').textContent = response.ok
            ? text + '! = ' + answer.data.factorial : answer.error;
    } catch {
        byId('panel').classList.add('error');
        byId('status').textContent = 'Нет связи';
        byId('reply').textContent = '—';
        byId('result').textContent = 'Проверьте, запущен ли сервер.';
    } finally {
        byId('send').disabled = false;
    }
}
form.addEventListener('submit', calculate);
form.requestSubmit();
