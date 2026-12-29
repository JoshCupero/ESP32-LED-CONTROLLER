const modeButtons = document.querySelectorAll(".modeButton")

modeButtons.forEach(button => {
    button.addEventListener("click", () => {
        const mode = button.dataset.mode;
        
        fetch(`/api/${mode}`, { method: "GET" });
    });
});