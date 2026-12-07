use tower_lsp::{LspService, Server};
use tower_lsp::{Client, LanguageServer, lsp_types::*};
use serde::{Deserialize, Serialize};
use std::collections::HashMap;

#[derive(Debug)]
struct Backend {
    client: Client,
    documents: HashMap<String, String>,
}

#[tower_lsp::async_trait]
impl LanguageServer for Backend {
    async fn initialize(&self, _: InitializeParams) -> Result<InitializeResult> {
        Ok(InitializeResult {
            capabilities: ServerCapabilities {
                text_document_sync: Some(TextDocumentSyncCapability::Kind(TextDocumentSyncKind::FULL)),
                hover_provider: Some(HoverProviderCapability::Simple),
                definition_provider: Some(OneOf::Left(true)),
                completion_provider: Some(CompletionOptions {
                    resolve_provider: Some(false),
                    trigger_characters: Some(vec![".".to_string(), ":".to_string()]),
                    ..Default::default()
                }),
                ..Default::default()
            },
            ..Default::default()
        })
    }

    async fn initialized(&self, _: InitializedParams) {
        self.client
            .log_message(MessageType::INFO, "Zrud Code LSP initialized")
            .await;
    }

    async fn shutdown(&self) -> Result<()> {
        Ok(())
    }

    async fn did_open(&self, params: DidOpenTextDocumentParams) {
        self.documents.insert(
            params.text_document.uri.to_string(),
            params.text_document.text,
        );
        self.publish_diagnostics(&params.text_document.uri).await;
    }

    async fn did_change(&self, params: DidChangeTextDocumentParams) {
        if let Some(content) = params.content_changes.first() {
            self.documents.insert(
                params.text_document.uri.to_string(),
                content.text.clone().unwrap_or_default(),
            );
        }
        self.publish_diagnostics(&params.text_document.uri).await;
    }

    async fn did_close(&self, params: DidCloseTextDocumentParams) {
        self.documents.remove(&params.text_document.uri.to_string());
    }

    async fn hover(&self, params: HoverParams) -> Result<Option<Hover>> {
        Ok(Some(Hover {
            contents: HoverContents::Scalar(MarkedString::String(
                "Zrud Code - hover info".to_string(),
            )),
            range: params.text_document_position_params.range,
        }))
    }

    async fn goto_definition(
        &self,
        params: GotoDefinitionParams,
    ) -> Result<Option<GotoDefinitionResponse>> {
        Ok(None)
    }

    async fn completion(
        &self,
        params: CompletionParams,
    ) -> Result<Option<CompletionResponse>> {
        let keywords = vec![
            "let", "const", "fn", "return", "if", "else", "while", "for",
            "match", "impl", "interface", "async", "await", "true", "false",
            "void", "mut", "pub", "priv", "use", "mod", "struct", "enum",
        ];

        let completions: Vec<CompletionItem> = keywords
            .into_iter()
            .map(|kw| CompletionItem {
                label: kw.to_string(),
                kind: Some(CompletionItemKind::KEYWORD),
                ..Default::default()
            })
            .collect();

        Ok(Some(CompletionResponse::Array(completions)))
    }
}

impl Backend {
    async fn publish_diagnostics(&self, uri: &Url) {
        let content = self.documents.get(uri.to_string()).unwrap_or(&String::new());
        let mut diagnostics = Vec::new();

        // Simple diagnostic: check for unused variables (placeholder)
        for (i, line) in content.lines().enumerate() {
            if line.contains("TODO") || line.contains("FIXME") {
                diagnostics.push(Diagnostic {
                    range: Range {
                        start: Position { line: i as u32, character: 0 },
                        end: Position { line: i as u32, character: line.len() as u32 },
                    },
                    severity: Some(DiagnosticSeverity::WARNING),
                    source: Some("zrud-lsp".to_string()),
                    message: format!("Marker found: {}", line.trim()),
                    ..Default::default()
                });
            }
        }

        self.client.publish_diagnostics(uri.clone(), diagnostics, None).await;
    }
}

#[tokio::main]
async fn main() {
    let (service, socket) = LspService::build(|client| Backend {
        client,
        documents: HashMap::new(),
    })
    .build();

    Server::new(std::io::stdin(), socket, service).await;
}
