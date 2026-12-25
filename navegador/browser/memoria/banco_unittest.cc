#include "navegador/browser/memoria/banco.h"

#include <algorithm>
#include <atomic>
#include <memory>
#include <string>
#include <vector>

#include "base/files/file_util.h"
#include "base/files/scoped_temp_dir.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/utf_string_conversions.h"
#include "base/time/time.h"
#include "base/timer/elapsed_timer.h"
#include "base/logging.h"
#include "base/rand_util.h"
#include "sql/database.h"
#include "sql/meta_table.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace navegador::memoria {
namespace {

class MemoriaBanco : public testing::Test {
 protected:
  void SetUp() override {
    ASSERT_TRUE(pasta_.CreateUniqueTempDir());
    banco_ = std::make_unique<Banco>(Arquivo());
    ASSERT_TRUE(banco_->Abrir());
  }

  base::FilePath Arquivo() const {
    return pasta_.GetPath().AppendASCII("Norte Memoria");
  }

  void Ler(const std::string& url,
           const std::u16string& titulo,
           const std::u16string& texto,
           base::Time quando = base::Time::Now(),
           const std::string& espaco = "pessoal",
           const std::string& container = "") {
    Leitura leitura;
    leitura.url = url;
    leitura.host = GURLHost(url);
    leitura.titulo = titulo;
    leitura.texto = texto;
    leitura.quando = quando;
    leitura.espaco = espaco;
    leitura.container = container;
    banco_->Lembrar(leitura);
  }

  // De quando a pessoa sai da aba: não conta visita.
  void Reler(const std::string& url,
             const std::u16string& texto,
             const std::string& container) {
    Leitura leitura;
    leitura.url = url;
    leitura.host = GURLHost(url);
    leitura.titulo = u"Relida";
    leitura.texto = texto;
    leitura.quando = base::Time::Now();
    leitura.espaco = "pessoal";
    leitura.container = container;
    leitura.visita = false;
    banco_->Lembrar(leitura);
  }

  // Fecha o banco, roda os comandos direto no arquivo (com a versão dele
  // trocada, se for o caso) e abre de novo.
  void Mexer(const std::vector<std::string>& comandos, int versao = 0) {
    banco_.reset();
    {
      sql::Database db(sql::DatabaseOptions(), "PageContentStore");
      ASSERT_TRUE(db.Open(Arquivo()));
      for (const std::string& comando : comandos) {
        ASSERT_TRUE(db.Execute(comando)) << comando;
      }
      if (versao) {
        sql::MetaTable meta;
        ASSERT_TRUE(meta.Init(&db, versao, versao));
        ASSERT_TRUE(meta.SetVersionNumber(versao));
      }
    }
    banco_ = std::make_unique<Banco>(Arquivo());
    ASSERT_TRUE(banco_->Abrir());
  }

  static std::string GURLHost(const std::string& url) {
    const size_t inicio = url.find("://") + 3;
    return url.substr(inicio, url.find('/', inicio) - inicio);
  }

  std::vector<std::string> Achar(const std::u16string& consulta,
                                 Filtro filtro = Filtro()) {
    filtro.consulta = consulta;
    std::vector<std::string> urls;
    for (const Resultado& r : banco_->Buscar(filtro)) {
      urls.push_back(r.url);
    }
    return urls;
  }

  base::ScopedTempDir pasta_;
  std::unique_ptr<Banco> banco_;
};

TEST_F(MemoriaBanco, AchaPeloTextoSemAcentoEPorPrefixo) {
  Ler("https://pt.wikipedia.org/wiki/Kintsugi", u"Kintsugi – Wikipédia",
      u"Kintsugi é a técnica japonesa de consertar cerâmica com ouro.");
  Ler("https://exemplo.com/receita", u"Bolo de cenoura",
      u"Misture a cenoura com o açúcar e asse por 40 minutos.");
  EXPECT_EQ(Achar(u"ceramica"),
            std::vector<std::string>{"https://pt.wikipedia.org/wiki/Kintsugi"});
  EXPECT_EQ(Achar(u"CERÂM japo"),
            std::vector<std::string>{"https://pt.wikipedia.org/wiki/Kintsugi"});
  EXPECT_EQ(Achar(u"acucar"),
            std::vector<std::string>{"https://exemplo.com/receita"});
  // Todas as palavras precisam estar.
  EXPECT_TRUE(Achar(u"ceramica cenoura").empty());
  EXPECT_TRUE(Achar(u"inexistente").empty());
}

TEST_F(MemoriaBanco, TrechoComDestaqueEFrase) {
  Ler("https://a.com/1", u"Um título",
      u"Primeira linha.\nO kintsugi conserta cerâmica com ouro em pó.");
  std::vector<Resultado> r = banco_->Buscar({.consulta = u"ouro"});
  ASSERT_EQ(r.size(), 1u);
  ASSERT_EQ(r[0].trecho.destaques.size(), 1u);
  const auto& [inicio, fim] = r[0].trecho.destaques[0];
  EXPECT_EQ(r[0].trecho.texto.substr(inicio, fim - inicio), u"ouro");
  EXPECT_NE(r[0].trecho.frase.find(u"ouro"), std::u16string::npos);
  EXPECT_EQ(r[0].visitas, 1);
}

TEST_F(MemoriaBanco, TituloValeMaisQueTexto) {
  Ler("https://a.com/texto", u"Outra coisa",
      u"Aqui se fala de vulcões, só de passagem, num texto comprido sobre "
      u"geografia, rios, montanhas, planícies e cidades.");
  Ler("https://a.com/titulo", u"Vulcões", u"Montanhas que soltam lava.");
  const std::vector<std::string> urls = Achar(u"vulcoes");
  ASSERT_EQ(urls.size(), 2u);
  EXPECT_EQ(urls[0], "https://a.com/titulo");
}

TEST_F(MemoriaBanco, VoltarAtualizaOTextoEContaVisita) {
  Ler("https://a.com/x", u"Página", u"texto antigo com abacate");
  Ler("https://a.com/x", u"Página", u"texto novo com banana");
  EXPECT_TRUE(Achar(u"abacate").empty());
  std::vector<Resultado> r = banco_->Buscar({.consulta = u"banana"});
  ASSERT_EQ(r.size(), 1u);
  EXPECT_EQ(r[0].visitas, 2);

  // A releitura (ao sair da aba) não conta visita.
  Leitura releitura;
  releitura.url = "https://a.com/x";
  releitura.host = "a.com";
  releitura.titulo = u"Página";
  releitura.texto = u"texto novo com banana e caju";
  releitura.quando = base::Time::Now();
  releitura.visita = false;
  banco_->Lembrar(releitura);
  r = banco_->Buscar({.consulta = u"caju"});
  ASSERT_EQ(r.size(), 1u);
  EXPECT_EQ(r[0].visitas, 2);

  banco_->SomarTempo("https://a.com/x", 90);
  r = banco_->Buscar({.consulta = u"caju"});
  EXPECT_EQ(r[0].segundos, 90);
}

TEST_F(MemoriaBanco, FiltrosDeEspacoEData) {
  const base::Time agora = base::Time::Now();
  Ler("https://a.com/velha", u"Velha", u"tema comum", agora - base::Days(20),
      "trabalho");
  Ler("https://a.com/nova", u"Nova", u"tema comum", agora, "pessoal");
  EXPECT_EQ(Achar(u"tema").size(), 2u);
  EXPECT_EQ(Achar(u"tema", {.espaco = "trabalho"}),
            std::vector<std::string>{"https://a.com/velha"});
  EXPECT_EQ(Achar(u"tema", {.desde = agora - base::Days(7)}),
            std::vector<std::string>{"https://a.com/nova"});
}

TEST_F(MemoriaBanco, RecentesEmOrdem) {
  const base::Time agora = base::Time::Now();
  Ler("https://a.com/1", u"Um", u"um", agora - base::Hours(2));
  Ler("https://a.com/2", u"Dois", u"dois", agora - base::Hours(1));
  Ler("https://a.com/3", u"Três", u"três", agora);
  std::vector<Resultado> r = banco_->Buscar(Filtro());
  ASSERT_EQ(r.size(), 3u);
  EXPECT_EQ(r[0].url, "https://a.com/3");
  EXPECT_EQ(r[2].url, "https://a.com/1");
  EXPECT_EQ(r[0].trecho.texto, u"três");
}

TEST_F(MemoriaBanco, Miniatura) {
  Ler("https://a.com/1", u"Um", u"um texto");
  EXPECT_FALSE(banco_->TemMiniatura("https://a.com/1", base::Days(1)));
  banco_->GuardarMiniatura("https://a.com/1", {1, 2, 3}, base::Time::Now());
  // Página que não está no banco: não guarda.
  banco_->GuardarMiniatura("https://a.com/fora", {4}, base::Time::Now());
  EXPECT_TRUE(banco_->TemMiniatura("https://a.com/1", base::Days(1)));
  std::vector<Resultado> r = banco_->Buscar({.consulta = u"texto"});
  ASSERT_EQ(r.size(), 1u);
  EXPECT_TRUE(r[0].tem_miniatura);
  EXPECT_EQ(banco_->Miniatura(r[0].id), (std::vector<uint8_t>{1, 2, 3}));
}

TEST_F(MemoriaBanco, Esquecer) {
  const base::Time agora = base::Time::Now();
  Ler("https://a.com/1", u"Um", u"palavra", agora - base::Days(3));
  Ler("https://sub.b.com/2", u"Dois", u"palavra", agora, "pessoal", "banco");
  Ler("https://b.com/3", u"Três", u"palavra", agora);
  Ler("https://xb.com/4", u"Quatro", u"palavra", agora);
  Ler("https://c.com/5", u"Cinco", u"palavra", agora, "pessoal", "banco");
  ASSERT_EQ(Achar(u"palavra").size(), 5u);

  banco_->EsquecerSite("b.com");
  EXPECT_EQ(Achar(u"palavra").size(), 3u);  // xb.com fica.

  banco_->EsquecerContainer("banco");
  EXPECT_EQ(Achar(u"palavra").size(), 2u);

  banco_->EsquecerPeriodo(agora - base::Days(4), agora - base::Days(2));
  EXPECT_EQ(Achar(u"palavra"), std::vector<std::string>{"https://xb.com/4"});

  banco_->EsquecerEnderecos({"https://xb.com/4"});
  EXPECT_TRUE(Achar(u"palavra").empty());
  EXPECT_EQ(banco_->Resumir().paginas, 0);
}

// O mesmo endereço lido em dois containers: excluir o da última leitura
// devolve a página como foi vista no outro, sem nada do que saiu.
TEST_F(MemoriaBanco, ContainerExcluidoSoLevaOQueFoiLidoNele) {
  const base::Time agora = base::Time::Now();
  Ler("https://a.com/painel", u"Painel da casa", u"contas de luz",
      agora - base::Hours(2), "casa", "pessoal");
  Ler("https://a.com/painel", u"Painel do banco", u"saldo xilofonezebra",
      agora - base::Hours(1), "trabalho", "banco");
  banco_->GuardarMiniatura("https://a.com/painel", {1}, agora);
  Ler("https://a.com/extrato", u"Extrato", u"saldo de ontem", agora,
      "trabalho", "banco");
  ASSERT_EQ(Achar(u"saldo").size(), 2u);

  banco_->EsquecerContainer("banco");
  EXPECT_TRUE(Achar(u"saldo").empty());
  EXPECT_TRUE(Achar(u"banco").empty());
  const std::vector<Resultado> r = banco_->Buscar({.consulta = u"luz"});
  ASSERT_EQ(r.size(), 1u);
  EXPECT_EQ(r[0].titulo, u"Painel da casa");
  EXPECT_EQ(r[0].container, "pessoal");
  EXPECT_EQ(r[0].espaco, "casa");
  EXPECT_EQ(r[0].ultima, agora - base::Hours(2));
  EXPECT_EQ(r[0].visitas, 2);
  // A miniatura podia ser do container que saiu.
  EXPECT_FALSE(r[0].tem_miniatura);

  // E nem as palavras ficam no arquivo.
  banco_->Limpar();
  banco_.reset();
  std::string bytes;
  ASSERT_TRUE(base::ReadFileToString(Arquivo(), &bytes));
  EXPECT_EQ(bytes.find("xilofonezebra"), std::string::npos);
}

// O container excluído não é o da última leitura: a página continua como está,
// e o que estava guardado dele sai.
TEST_F(MemoriaBanco, ContainerExcluidoDeUmaLeituraAntiga) {
  const base::Time agora = base::Time::Now();
  Ler("https://a.com/1", u"Um", u"texto xilofonezebra", agora - base::Hours(2),
      "trabalho", "banco");
  Ler("https://a.com/1", u"Um", u"texto de casa", agora, "casa", "pessoal");
  banco_->EsquecerContainer("banco");
  EXPECT_EQ(Achar(u"casa").size(), 1u);
  // Sem a leitura do outro, o último container leva a página.
  banco_->EsquecerContainer("pessoal");
  EXPECT_EQ(banco_->Resumir().paginas, 0);
  banco_->Limpar();
  banco_.reset();
  std::string bytes;
  ASSERT_TRUE(base::ReadFileToString(Arquivo(), &bytes));
  EXPECT_EQ(bytes.find("xilofonezebra"), std::string::npos);
}

// Uma aba do container excluído ainda estava aberta: ao sair dela, o texto não
// volta pra página que ficou por causa do outro container.
TEST_F(MemoriaBanco, ReleituraNaoTrazDeVoltaOContainerExcluido) {
  Ler("https://a.com/1", u"Um", u"texto de casa", base::Time::Now(), "casa",
      "pessoal");
  Ler("https://a.com/1", u"Um", u"segredo do banco", base::Time::Now(),
      "trabalho", "banco");
  // No container de antes, a releitura vale.
  Reler("https://a.com/1", u"texto de casa com comentários", "pessoal");
  EXPECT_EQ(Achar(u"comentários").size(), 1u);
  banco_->EsquecerContainer("banco");
  Reler("https://a.com/1", u"segredo do banco", "banco");
  EXPECT_TRUE(Achar(u"segredo").empty());
  EXPECT_EQ(Achar(u"comentários").size(), 1u);
}

// Apagar um período leva também a leitura dele que só estava guardada pro caso
// de a página voltar a ela.
TEST_F(MemoriaBanco, PeriodoLevaAsLeiturasGuardadas) {
  const base::Time agora = base::Time::Now();
  for (const std::string& url : {"https://a.com/1", "https://a.com/2"}) {
    Ler(url, u"Página", u"texto de ontem", agora - base::Days(1), "casa",
        "pessoal");
    Ler(url, u"Página", u"texto de hoje", agora, "trabalho", "banco");
  }
  banco_->EsquecerEnderecosNoPeriodo({"https://a.com/1"},
                                     agora - base::Days(2),
                                     agora - base::Hours(1));
  EXPECT_EQ(Achar(u"hoje").size(), 2u);
  banco_->EsquecerContainer("banco");
  EXPECT_EQ(Achar(u"ontem"), std::vector<std::string>{"https://a.com/2"});

  Ler("https://a.com/2", u"Página", u"texto de hoje", agora, "trabalho",
      "banco");
  banco_->EsquecerPeriodo(agora - base::Days(2), agora - base::Hours(1));
  EXPECT_EQ(Achar(u"hoje").size(), 1u);
  banco_->EsquecerContainer("banco");
  EXPECT_EQ(banco_->Resumir().paginas, 0);
}

// Da versão 1 (sem a tabela das leituras): nada se perde, e excluir um
// container acha as páginas dele.
TEST_F(MemoriaBanco, MigraDaVersao1) {
  const base::Time agora = base::Time::Now();
  Ler("https://a.com/1", u"Um", u"palavra", agora - base::Hours(1), "casa",
      "pessoal");
  Ler("https://a.com/2", u"Dois", u"palavra", agora, "trabalho", "banco");
  banco_->GuardarMiniatura("https://a.com/1", {1}, agora);
  Mexer({"DROP TABLE leituras"}, /*versao=*/1);
  EXPECT_EQ(Achar(u"palavra").size(), 2u);
  EXPECT_TRUE(banco_->TemMiniatura("https://a.com/1", base::Days(1)));

  // As leituras de antes passam a contar.
  Ler("https://a.com/2", u"Dois", u"palavra em casa", agora, "casa",
      "pessoal");
  banco_->EsquecerContainer("banco");
  EXPECT_EQ(Achar(u"palavra").size(), 2u);
  banco_->EsquecerContainer("pessoal");
  EXPECT_EQ(banco_->Resumir().paginas, 0);
}

// Voltou pra um Norte da versão 1 e depois pra este: o antigo não anota as
// leituras, e o que ele escreveu não pode ficar fora do container certo.
TEST_F(MemoriaBanco, AcertaOQueUmNorteAntigoEscreveu) {
  const base::Time agora = base::Time::Now();
  Ler("https://a.com/1", u"Um", u"texto de casa", agora - base::Hours(3),
      "casa", "pessoal");
  Ler("https://a.com/2", u"Dois", u"outra de casa", agora - base::Hours(2),
      "casa", "pessoal");
  // A primeira relida no banco, por cima, e a segunda apagada.
  Mexer({"UPDATE paginas SET container = 'banco', ultima = ultima + 7200000000 "
         "WHERE url = 'https://a.com/1'",
         "DELETE FROM paginas WHERE url = 'https://a.com/2'"});
  // Entra no lugar (e com o número) da que saiu, sem herdar a leitura dela.
  Ler("https://a.com/3", u"Três", u"mais uma", agora, "trabalho", "banco");
  ASSERT_EQ(banco_->Resumir().paginas, 2);
  banco_->EsquecerContainer("banco");
  EXPECT_EQ(banco_->Resumir().paginas, 0);
}

TEST_F(MemoriaBanco, EsquecerTudoEResumo) {
  Ler("https://a.com/1", u"Um", u"palavra");
  Ler("https://a.com/2", u"Dois", u"palavra");
  banco_->GuardarMiniatura("https://a.com/1", {1}, base::Time::Now());
  Resumo resumo = banco_->Resumir();
  EXPECT_EQ(resumo.paginas, 2);
  EXPECT_GT(resumo.bytes, 0);
  EXPECT_FALSE(resumo.mais_antiga.is_null());
  banco_->EsquecerTudo();
  EXPECT_TRUE(Achar(u"palavra").empty());
  EXPECT_EQ(banco_->Resumir().paginas, 0);
  // Continua funcionando depois.
  Ler("https://a.com/3", u"Três", u"palavra");
  EXPECT_EQ(Achar(u"palavra").size(), 1u);
}

TEST_F(MemoriaBanco, Podar) {
  const base::Time agora = base::Time::Now();
  Ler("https://a.com/velha", u"Velha", u"palavra", agora - base::Days(100));
  Ler("https://a.com/nova", u"Nova", u"palavra", agora);
  Ler("https://a.com/outra", u"Outra", u"palavra", agora);
  banco_->GuardarMiniatura("https://a.com/nova", {1}, agora - base::Days(40));
  banco_->GuardarMiniatura("https://a.com/outra", {2}, agora);
  banco_->Podar(agora - base::Days(90), agora - base::Days(30), 10);
  EXPECT_EQ(Achar(u"palavra").size(), 2u);
  EXPECT_FALSE(banco_->TemMiniatura("https://a.com/nova", base::Days(365)));
  EXPECT_TRUE(banco_->TemMiniatura("https://a.com/outra", base::Days(1)));
  // Sem prazo pras páginas, só o teto das miniaturas.
  banco_->GuardarMiniatura("https://a.com/nova", {1}, agora - base::Hours(1));
  banco_->Podar(base::Time(), agora - base::Days(30), 1);
  EXPECT_EQ(Achar(u"palavra").size(), 2u);
  EXPECT_FALSE(banco_->TemMiniatura("https://a.com/nova", base::Days(365)));
  EXPECT_TRUE(banco_->TemMiniatura("https://a.com/outra", base::Days(1)));
}

TEST_F(MemoriaBanco, Japones) {
  Ler("https://ja.example/1", u"日本語の勉強",
      u"私は毎日日本語を勉強しています。漢字は難しいです。");
  EXPECT_EQ(Achar(u"勉強").size(), 1u);
  EXPECT_EQ(Achar(u"漢字").size(), 1u);
  EXPECT_EQ(Achar(u"日本語").size(), 1u);
  EXPECT_TRUE(Achar(u"中国語").empty());
  std::vector<Resultado> r = banco_->Buscar({.consulta = u"漢字"});
  ASSERT_EQ(r.size(), 1u);
  ASSERT_FALSE(r[0].trecho.destaques.empty());
  EXPECT_TRUE(r[0].trecho.frase.starts_with(u"漢字"));
}

TEST_F(MemoriaBanco, ConsultaEstranhaNaoQuebra) {
  Ler("https://a.com/1", u"Um", u"NEAR AND OR NOT \"aspas\" * ( ) ^ :");
  for (const char16_t* consulta :
       {u"\"", u"\"\"", u"*", u"NEAR(", u"a:b", u"^x", u"( ) AND", u"OR",
        u"col:texto", u"-x", u"\u0000x"}) {
    banco_->Buscar({.consulta = consulta});
  }
  EXPECT_EQ(Achar(u"aspas").size(), 1u);
  EXPECT_EQ(Achar(u"NEAR").size(), 1u);
}

TEST_F(MemoriaBanco, ArquivoEstragadoComecaDeNovo) {
  Ler("https://a.com/1", u"Um", u"palavra");
  banco_.reset();
  ASSERT_TRUE(base::WriteFile(Arquivo(), "isto não é um banco SQLite"));
  banco_ = std::make_unique<Banco>(Arquivo());
  ASSERT_TRUE(banco_->Abrir());
  EXPECT_TRUE(Achar(u"palavra").empty());
  Ler("https://a.com/2", u"Dois", u"palavra");
  EXPECT_EQ(Achar(u"palavra").size(), 1u);
}

// A abertura precisa gravar (as tabelas de uma versão nova do Norte) e não
// consegue: nada do que a pessoa guardou pode sumir por isso.
TEST_F(MemoriaBanco, SemPoderGravarOArquivoFicaComoEsta) {
  Ler("https://a.com/1", u"Um", u"palavra guardada");
  Mexer({"DROP TABLE leituras"}, /*versao=*/1);
  banco_.reset();
  // Só o arquivo: na pasta ainda dá pra apagar, que é o que não pode
  // acontecer.
  ASSERT_TRUE(base::SetPosixFilePermissions(Arquivo(), 0400));
  banco_ = std::make_unique<Banco>(Arquivo());
  EXPECT_FALSE(banco_->Abrir());
  banco_.reset();
  ASSERT_TRUE(base::SetPosixFilePermissions(Arquivo(), 0600));
  banco_ = std::make_unique<Banco>(Arquivo());
  ASSERT_TRUE(banco_->Abrir());
  EXPECT_EQ(Achar(u"guardada").size(), 1u);
}

TEST_F(MemoriaBanco, ReabreComOQueTinha) {
  Ler("https://a.com/1", u"Um", u"palavra guardada");
  banco_.reset();
  banco_ = std::make_unique<Banco>(Arquivo());
  ASSERT_TRUE(banco_->Abrir());
  EXPECT_EQ(Achar(u"guardada").size(), 1u);
}

// A releitura de quando a pessoa sai da aba (sem contar visita).
TEST_F(MemoriaBanco, ReleituraNaoTrazDeVoltaOQueFoiEsquecido) {
  Ler("https://a.com/1", u"Um", u"segredo guardado aqui");
  ASSERT_EQ(Achar(u"segredo").size(), 1u);
  banco_->EsquecerEnderecos({"https://a.com/1"});
  Leitura releitura;
  releitura.url = "https://a.com/1";
  releitura.host = "a.com";
  releitura.titulo = u"Um";
  releitura.texto = u"segredo guardado aqui e mais um pouco";
  releitura.quando = base::Time::Now();
  releitura.visita = false;
  banco_->Lembrar(releitura);
  EXPECT_TRUE(Achar(u"segredo").empty());
  EXPECT_EQ(banco_->Resumir().paginas, 0);
  // Uma visita de verdade guarda de novo.
  Ler("https://a.com/1", u"Um", u"segredo guardado aqui");
  EXPECT_EQ(Achar(u"segredo").size(), 1u);
}

TEST_F(MemoriaBanco, ReleituraAtualizaOQueEstaGuardado) {
  Ler("https://a.com/1", u"Um", u"o começo do artigo");
  Leitura releitura;
  releitura.url = "https://a.com/1";
  releitura.host = "a.com";
  releitura.titulo = u"Um";
  releitura.texto = u"o começo do artigo e os comentários carregados depois";
  releitura.quando = base::Time::Now();
  releitura.visita = false;
  banco_->Lembrar(releitura);
  const std::vector<Resultado> r = banco_->Buscar({.consulta = u"comentários"});
  ASSERT_EQ(r.size(), 1u);
  EXPECT_EQ(r[0].visitas, 1);
}

// Um item apagado na página do histórico: o endereço num dia.
TEST_F(MemoriaBanco, ApagaOEnderecoSoSeFoiLidoNoPeriodo) {
  const base::Time agora = base::Time::Now();
  Ler("https://a.com/ontem", u"Ontem", u"palavra lida ontem",
      agora - base::Days(1));
  Ler("https://a.com/hoje", u"Hoje", u"palavra lida hoje", agora);
  Ler("https://a.com/outra", u"Outra", u"palavra de outra página", agora);
  banco_->EsquecerEnderecosNoPeriodo(
      {"https://a.com/ontem", "https://a.com/hoje", "https://nada.com/"},
      agora - base::Hours(1), agora + base::Hours(1));
  std::vector<std::string> ficaram = Achar(u"palavra");
  std::ranges::sort(ficaram);
  EXPECT_EQ(ficaram, (std::vector<std::string>{"https://a.com/ontem",
                                                "https://a.com/outra"}));
}

// As palavras de uma página apagada saem do arquivo (o índice só marcava a
// linha como apagada).
TEST_F(MemoriaBanco, LimparTiraDoArquivoAsPalavrasApagadas) {
  Ler("https://a.com/1", u"Um", u"xilofonezebra e mais palavras do texto");
  Ler("https://a.com/2", u"Dois", u"outra página que fica guardada");
  banco_->EsquecerEnderecos({"https://a.com/1"});
  banco_->Limpar();
  EXPECT_EQ(Achar(u"guardada").size(), 1u);
  banco_.reset();
  std::string bytes;
  ASSERT_TRUE(base::ReadFileToString(Arquivo(), &bytes));
  EXPECT_EQ(bytes.find("xilofonezebra"), std::string::npos);
  EXPECT_NE(bytes.find("guardada"), std::string::npos);
}

// Apagou e fechou antes de limpar: a marca fica no arquivo, e a limpeza
// seguinte (a poda) faz o serviço.
TEST_F(MemoriaBanco, LimpaNaProximaAberturaOQueFicouPendente) {
  Ler("https://a.com/1", u"Um", u"xilofonezebra e mais palavras do texto");
  Ler("https://a.com/2", u"Dois", u"outra página que fica guardada");
  banco_->EsquecerEnderecos({"https://a.com/1"});
  banco_.reset();
  banco_ = std::make_unique<Banco>(Arquivo());
  ASSERT_TRUE(banco_->Abrir());
  banco_->Podar(base::Time(), base::Time(), 4000);
  banco_.reset();
  std::string bytes;
  ASSERT_TRUE(base::ReadFileToString(Arquivo(), &bytes));
  EXPECT_EQ(bytes.find("xilofonezebra"), std::string::npos);
}

// Voltar pra uma versão antiga do Norte não apaga o que a nova guardou.
TEST_F(MemoriaBanco, ArquivoDeVersaoMaisNovaFicaComoEsta) {
  Ler("https://a.com/1", u"Um", u"palavra guardada");
  banco_.reset();
  {
    sql::Database db(sql::DatabaseOptions(), "PageContentStore");
    ASSERT_TRUE(db.Open(Arquivo()));
    sql::MetaTable meta;
    ASSERT_TRUE(meta.Init(&db, 1, 1));
    ASSERT_TRUE(meta.SetVersionNumber(99));
    ASSERT_TRUE(meta.SetCompatibleVersionNumber(99));
  }
  const int64_t tamanho = base::GetFileSize(Arquivo()).value_or(0);
  banco_ = std::make_unique<Banco>(Arquivo());
  EXPECT_FALSE(banco_->Abrir());
  EXPECT_TRUE(Achar(u"palavra").empty());
  Ler("https://a.com/2", u"Dois", u"palavra");
  banco_.reset();
  EXPECT_EQ(base::GetFileSize(Arquivo()).value_or(0), tamanho);
}

// A busca que já ficou pra trás (a pessoa digitou outra letra) nem roda.
TEST_F(MemoriaBanco, BuscaUltrapassadaNaoRoda) {
  Ler("https://a.com/1", u"Um", u"palavra guardada");
  Filtro filtro;
  filtro.consulta = u"palavra";
  filtro.pedido = std::make_shared<std::atomic<int>>(2);
  filtro.numero_do_pedido = 1;
  EXPECT_TRUE(banco_->Buscar(filtro).empty());
  filtro.numero_do_pedido = 2;
  EXPECT_EQ(banco_->Buscar(filtro).size(), 1u);
}

// A linha do tempo (sem busca) mostra o começo do texto.
TEST_F(MemoriaBanco, LinhaDoTempoTrazOComecoDoTexto) {
  // (Parágrafo "de verdade": a primeira linha com 60 letras ou mais.)
  std::u16string texto =
      u"Primeiro parágrafo de verdade do artigo, com uma frase bem comprida "
      u"pra contar como texto.";
  texto += u"\n" + std::u16string(20000, u'x');
  Ler("https://a.com/1", u"Um", texto);
  const std::vector<Resultado> r = banco_->Buscar(Filtro());
  ASSERT_EQ(r.size(), 1u);
  EXPECT_TRUE(r[0].trecho.texto.starts_with(u"Primeiro parágrafo"));
}


// Rodar à mão: --gtest_also_run_disabled_tests --gtest_filter=*Desempenho*
TEST_F(MemoriaBanco, DISABLED_Desempenho) {
  // 5 mil páginas de ~12 mil letras com palavras sorteadas de um vocabulário
  // de 20 mil (o tamanho de um ano de leitura).
  std::vector<std::u16string> vocabulario;
  for (int i = 0; i < 20000; ++i) {
    std::u16string palavra;
    const int letras = 3 + base::RandIntInclusive(0, 8);
    for (int j = 0; j < letras; ++j) {
      palavra.push_back(u'a' + base::RandIntInclusive(0, 25));
    }
    vocabulario.push_back(palavra);
  }
  base::ElapsedTimer gravar;
  for (int p = 0; p < 5000; ++p) {
    std::u16string texto;
    while (texto.size() < 12000) {
      texto += vocabulario[base::RandIntInclusive(0, 19999)];
      texto += base::RandIntInclusive(0, 12) == 0 ? u"\n" : u" ";
    }
    Ler("https://site" + base::NumberToString(p % 300) + ".com/p" +
            base::NumberToString(p),
        vocabulario[base::RandIntInclusive(0, 19999)] + u" " +
            vocabulario[base::RandIntInclusive(0, 19999)],
        texto, base::Time::Now() - base::Minutes(p));
  }
  LOG(ERROR) << "gravar 5000: " << gravar.Elapsed();
  LOG(ERROR) << "arquivo: " << banco_->Resumir().bytes / 1024 / 1024 << " MB";
  for (const std::u16string& consulta :
       {vocabulario[7], vocabulario[7].substr(0, 2),
        vocabulario[9] + u" " + vocabulario[10],
        vocabulario[3].substr(0, 3) + u" " + vocabulario[4].substr(0, 3)}) {
    base::ElapsedTimer buscar;
    std::vector<Resultado> r = banco_->Buscar({.consulta = consulta});
    LOG(ERROR) << "buscar '" << consulta << "': " << r.size() << " em "
               << buscar.Elapsed();
  }
  base::ElapsedTimer recentes;
  banco_->Buscar(Filtro());
  LOG(ERROR) << "recentes: " << recentes.Elapsed();
}

}  // namespace
}  // namespace navegador::memoria
