
const modeButtons = document.querySelectorAll(".modeButton");
const brightnessSlider = document.getElementById("brightnessSlider");
const brightnessValue = document.getElementById("brightnessValue");

// Mode selection
modeButtons.forEach(button => {
    button.addEventListener("click", () => {
        const mode = button.dataset.mode;

        fetch(`/api/mode?mode=${mode}`);
    });
});

// Brightness control
brightnessSlider.addEventListener("input", () => {
    const brightness = brightnessSlider.value;

    brightnessValue.textContent = brightness;

    fetch(`/brightness?b=${brightness}`);
});
