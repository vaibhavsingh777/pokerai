const form = document.querySelector('form');
const inputs = [...form.querySelectorAll('input')];
const statusLine = document.querySelector('#status');
const results = [...document.querySelectorAll('.row b')];
let revision = 0;

function update() {
  revision++;
  for (const input of inputs) {
    input.parentElement.querySelector('output').value = input.name === 'budget'
      ? (input.value / 100).toFixed(2) + ' pots' : input.value + '%';
  }
  document.querySelector('code').textContent =
    './build/pokerai ' + inputs.map(i => (i.value / 100).toFixed(2)).join(' ');
  results.forEach(el => el.textContent = '—');
  statusLine.textContent = 'Run the model to evaluate these inputs.';
}

async function evaluate(event) {
  event.preventDefault();
  const current = ++revision;
  const query = new URLSearchParams(inputs.map(i => [i.name, i.value / 100]));
  statusLine.textContent = 'Running…';
  try {
    const response = await fetch('/evaluate?' + query);
    if (!response.ok) throw new Error();
    const data = await response.json();
    if (current !== revision) return;
    for (const el of results) {
      const value = data[el.id];
      el.textContent = !Number.isFinite(Number(value)) ? value :
        el.id === 'call' ? (100 * value).toFixed(1) + '%' : Number(value).toFixed(4);
    }
    statusLine.textContent = Object.values(data).includes('TODO')
      ? 'TODO means the C++ function is unfinished. Edit src/, run make, then try again.'
      : 'Output from build/pokerai. Run make test to check correctness.';
  } catch {
    if (current !== revision) return;
    results.forEach(el => el.textContent = '—');
    statusLine.textContent = 'Could not run the model. Check make web and try the terminal command below.';
  }
}

form.addEventListener('input', update);
form.addEventListener('submit', evaluate);
for (const button of document.querySelectorAll('[data-values]')) {
  button.onclick = () => {
    const values = button.dataset.values.split(',');
    inputs.forEach((input, i) => input.value = values[i]);
    update();
    form.requestSubmit();
  };
}
update();
form.requestSubmit();
