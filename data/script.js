
const modeButtons = document.querySelectorAll(".modeButton");
const powerButton = document.getElementById("powerButton");
const brightnessSlider = document.getElementById("brightnessSlider");
const brightnessValue = document.getElementById("brightnessValue");
const colorPicker = document.getElementById("colorPicker");

// Mode selection
modeButtons.forEach(button => {
    button.addEventListener("click", () => {
        modeButtons.forEach(btn => btn.classList.remove("selected"));
        button.classList.add("selected");
        const mode = button.dataset.mode;
        fetch(`/api/mode?mode=${mode}`);
    });
});

// Power control
powerButton.addEventListener("click", () => {
    powerButton.classList.toggle("selected");

    const power = powerButton.classList.contains("selected") ? 1 : 0;

    fetch(`/api/power?power=${power}`);
});

// Brightness control
brightnessSlider.addEventListener("input", () => {
    const brightness = brightnessSlider.value;

    brightnessValue.textContent = brightness;

    fetch(`/brightness?b=${brightness}`);
});

// Color control
colorPicker.addEventListener("input", () => {
    const hex = colorPicker.value;

    const r = parseInt(hex.slice(1, 3), 16);
    const g = parseInt(hex.slice(3, 5), 16);
    const b = parseInt(hex.slice(5, 7), 16);

    fetch(`/color?r=${r}&g=${g}&b=${b}`);
});