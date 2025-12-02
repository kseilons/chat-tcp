// Управление плагинами через веб-интерфейс

const codeEditor = document.getElementById('codeEditor');
const compileBtn = document.getElementById('compileBtn');
const clearBtn = document.getElementById('clearBtn');
const output = document.getElementById('output');
const statusText = document.getElementById('statusText');

// Загрузка статуса плагина при загрузке страницы
async function loadPluginStatus() {
    try {
        const response = await fetch('/plugin-status');
        const data = await response.json();
        
        if (data.loaded) {
            statusText.textContent = `Загружен (команда: #${data.command})`;
            statusText.className = 'status-value loaded';
        } else {
            statusText.textContent = 'Не загружен';
            statusText.className = 'status-value not-loaded';
        }
    } catch (error) {
        statusText.textContent = 'Ошибка загрузки статуса';
        statusText.className = 'status-value not-loaded';
    }
}

// Показать вывод
function showOutput(message, type) {
    output.textContent = message;
    output.className = `output show ${type}`;
}

// Компиляция и загрузка плагина
compileBtn.addEventListener('click', async () => {
    const code = codeEditor.value.trim();
    
    if (!code) {
        showOutput('Введите код плагина!', 'error');
        return;
    }
    
    // Отключаем кнопку и показываем процесс
    compileBtn.disabled = true;
    compileBtn.innerHTML = '<div class="loader"></div> Компиляция...';
    showOutput('Компиляция плагина...', 'info');
    
    try {
        const response = await fetch('/compile-plugin', {
            method: 'POST',
            headers: {
                'Content-Type': 'text/plain'
            },
            body: code
        });
        
        const data = await response.json();
        
        if (data.success) {
            showOutput('✅ Плагин успешно скомпилирован и загружен!\n\n' + data.message, 'success');
            await loadPluginStatus();
        } else {
            showOutput('❌ Ошибка компиляции:\n\n' + data.message, 'error');
        }
    } catch (error) {
        showOutput('❌ Ошибка при отправке запроса: ' + error.message, 'error');
    } finally {
        compileBtn.disabled = false;
        compileBtn.innerHTML = '🚀 Скомпилировать и загрузить';
    }
});

// Удаление плагина
clearBtn.addEventListener('click', async () => {
    if (!confirm('Вы уверены, что хотите выгрузить текущий плагин?')) {
        return;
    }
    
    clearBtn.disabled = true;
    showOutput('Выгрузка плагина...', 'info');
    
    try {
        const response = await fetch('/remove-plugin', {
            method: 'POST'
        });
        
        const data = await response.json();
        
        if (data.success) {
            showOutput('✅ ' + data.message, 'success');
            await loadPluginStatus();
        } else {
            showOutput('❌ ' + data.message, 'error');
        }
    } catch (error) {
        showOutput('❌ Ошибка при отправке запроса: ' + error.message, 'error');
    } finally {
        clearBtn.disabled = false;
    }
});

// Автоматическая загрузка статуса при загрузке страницы
loadPluginStatus();

// Обновление статуса каждые 5 секунд
setInterval(loadPluginStatus, 5000);
