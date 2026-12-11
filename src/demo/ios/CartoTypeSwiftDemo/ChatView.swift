//
//  ChatView.swift
//  CartoTypeSwiftDemo
//
//  Created by Graham Asher on 12/08/2026.
//  Copyright © 2026 CartoType Ltd. All rights reserved.
//

import SwiftUI

// MARK: - Data Model
struct ChatMessage: Identifiable {
    let id = UUID()
    let text: String
    let isUser: Bool
}

// MARK: - View Model
class ChatViewModel: ObservableObject
    {
    @Published var messages: [ChatMessage] = []
    @Published var inputText: String = ""
    @Published var isThinking: Bool = false
    
    // Closure to pass the prompt back to your C++ framework in SceneDelegate
    var onSendPrompt: ((String) -> Void)?
    var onClose: (() -> Void)?

    func sendMessage()
        {
        let trimmedPrompt = inputText.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !trimmedPrompt.isEmpty else { return }
        
        // Add user message to UI
        messages.append(ChatMessage(text: trimmedPrompt, isUser: true))
            
        // Turn on the thinking indicator
        isThinking = true
        
        // Trigger framework query
        onSendPrompt?(trimmedPrompt)
        
        // Clear text field
        inputText = ""
        }

    func receiveResponse(_ text: String)
        {
        // Ensure UI updates happen on the main thread
        DispatchQueue.main.async
            {
            self.isThinking = false
            self.messages.append(ChatMessage(text: text, isUser: false))
            }
        }
    }

// MARK: - Views
struct ChatView: View {
    @ObservedObject var viewModel: ChatViewModel

    var body: some View {
        VStack(spacing: 0) {
            // Header
            HStack {
                Spacer()
                Text("CartoType Field Assistant")
                    .font(.headline)
                Spacer()
                
                // New Dismiss Button
                Button(action: {
                    viewModel.onClose?()
                }) {
                    Image(systemName: "xmark.circle.fill")
                        .foregroundColor(Color(.systemGray3))
                        .imageScale(.large)
                }
            }
            .padding(.horizontal)
            .padding(.top, 16)
            .padding(.bottom, 8)
            
            Divider()
            
            // Scrolling Message List
            ScrollViewReader
                {
                proxy in
                ScrollView
                    {
                    LazyVStack(spacing: 12)
                        {
                        ForEach(viewModel.messages)
                            { message in
                            MessageBubble(message: message)
                                .id(message.id)
                            }
                        }.padding()
                    if (viewModel.isThinking)
                        {
                        TypingIndicatorView()
                        }
                    }
                .onChange(of: viewModel.messages.count)
                    {
                    if let lastMessage = viewModel.messages.last
                        {
                        withAnimation
                            {
                            proxy.scrollTo(lastMessage.id, anchor: .bottom)
                            }
                        }
                    }
                }
            
            // Input Area
            HStack {
                TextField("Ask the field assistant...", text: $viewModel.inputText, axis: .vertical)
                    .textFieldStyle(RoundedBorderTextFieldStyle())
                    .lineLimit(1...5)
                    .onSubmit {
                        viewModel.sendMessage()
                    }
                
                Button(action: {
                    viewModel.sendMessage()
                }) {
                    Image(systemName: "arrow.up.circle.fill")
                        .resizable()
                        .frame(width: 30, height: 30)
                        .foregroundColor(.blue)
                }
                .disabled(viewModel.inputText.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty)
                .padding(.bottom, 2)
            }
            .padding()
            .background(Color(.systemGray6))
        }
        .background(Color(.systemBackground))
    }
}

struct MessageBubble: View {
    let message: ChatMessage
    
    var body: some View {
        HStack {
            if message.isUser { Spacer(minLength: 40) }
            
            // Use our helper to parse the Markdown safely
            Text(getMarkdownText(from: message.text))
                .padding(12)
                .background(message.isUser ? Color.blue : Color(.systemGray5))
                .foregroundColor(message.isUser ? .white : .primary)
                .cornerRadius(16)
            
            if !message.isUser { Spacer(minLength: 40) }
        }
    }
    
    // Helper function to safely render Markdown, with a fallback
    private func getMarkdownText(from string: String) -> AttributedString {
        do {
            // Tell iOS to parse bold/italics but LEAVE the line breaks and list numbers alone
            return try AttributedString(
                markdown: string,
                options: AttributedString.MarkdownParsingOptions(interpretedSyntax: .inlineOnlyPreservingWhitespace)
            )
        } catch {
            // If the AI outputs broken/invalid Markdown, safely fall back to raw text
            return AttributedString(string)
        }
    }
    
}

struct TypingIndicatorView: View
    {
    @State private var animating = false
    
    var body: some View
        {
        HStack(alignment: .bottom)
            {
            // Left alignment for AI response bubble layout
            HStack(spacing: 6)
                {
                ForEach(0..<3)
                    {
                    index in
                    Circle()
                        .fill(Color.secondary)
                        .frame(width: 8, height: 8)
                        .opacity(animating ? 0.3 : 1.0)
                        .animation(
                            .easeInOut(duration: 0.6)
                            .repeatForever()
                            .delay(Double(index) * 0.2),
                            value: animating
                        )
                    }
                }
                .padding(12)
                .background(Color(.systemGray5))
                .cornerRadius(16)
            
            Spacer(minLength: 40)
            }
        .padding(.horizontal)
        .onAppear
            {
            animating = true
            }
        }
    }



