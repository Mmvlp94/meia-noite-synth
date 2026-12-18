# Meia Noite Synth (VST3)

Sintetizador simples da Meia Noite Produções: 8 vozes, onda Seno/Serra/Quadrada, Attack, Release, Filtro e Volume.

## Gerar o .vst3 para Windows (grátis, sem instalar nada)

1. Entre em https://github.com e crie uma conta, se ainda não tiver.
2. Clique em **+ > New repository**. Nome: `meia-noite-synth`. Marque **Public**. Clique em **Create repository**.
3. Na página do repositório, clique em **uploading an existing file**.
4. Arraste **todo o conteúdo desta pasta** (incluindo a pasta `.github`) e clique em **Commit changes**.
5. Abra a aba **Actions**. A compilação começa sozinha e leva de 5 a 10 minutos.
6. Quando aparecer o ✅ verde, clique na execução e, embaixo, em **MeiaNoiteSynth-VST3-Windows** para baixar o zip.

## Instalar

1. Extraia o zip. Dentro dele está a pasta `Meia Noite Synth.vst3`.
2. Copie essa pasta inteira para `C:\Program Files\Common Files\VST3`.
3. Na DAW, reescaneie os plugins. Ele aparece como instrumento, em "Meia Noite Producoes".

## Observações

- Este projeto usa o JUCE com licença AGPLv3, por isso o repositório precisa ser público. Para vender o plugin ou fechar o código, é preciso uma licença paga do JUCE.
- O plugin já inclui o runtime do Visual C++, então não precisa instalar nada extra no PC.
