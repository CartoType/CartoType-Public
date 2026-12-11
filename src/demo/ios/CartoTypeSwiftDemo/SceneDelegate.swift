//
//  SceneDelegate.swift
//  CartoTypeSwiftDemo
//
//  Copyright © 2026 CartoType Ltd. All rights reserved.
//

import Foundation
import UIKit
import SwiftUI
import CartoType

class SceneDelegate: UIResponder, UIWindowSceneDelegate, CtAIAsyncProtocol, CtAskFieldAssistantAsyncProtocol
{
    var window: UIWindow?
    var m_framework: CartoTypeFramework!
    var m_view_controller: ViewController!
    var m_chat_view_model: ChatViewModel?
    var m_ai_loaded: Bool = false
    var m_asset_pushpin_id: UInt64 = 0

    func scene(_ scene: UIScene, willConnectTo session: UISceneSession, options connectionOptions: UIScene.ConnectionOptions)
        {
        // Ensure we have a valid UIWindowScene
        guard let windowScene = (scene as? UIWindowScene) else
            {
            return
            }
        
        // 1. Set up the Window
        let bounds = windowScene.coordinateSpace.bounds
        let window = UIWindow(windowScene: windowScene)
        self.window = window
        
        // 2. Set up CartoType Framework
        let scale = windowScene.screen.scale
        let width = bounds.width * scale
        let height = bounds.height * scale
        let param = CartoTypeFrameworkParam()
            
        //param.mapFileName = "central_england_and_wales"

        // Uncomment the following section (and change the map file name) to use a file uploaded to the app's sandbox using the Mac finder.
        let urls = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask)
        let filename = "britain_and_ireland_tech.ctm1"
        let file_url = urls[0].appendingPathComponent(filename)
        param.mapFileName = file_url.path
        
        param.styleSheetFileName = "standard"
        param.fontFileName = "DejaVuSans"
        param.viewWidth = Int32(width)
        param.viewHeight = Int32(height)
        m_framework = CartoTypeFramework(param: param)!
        m_framework.license("mylicensekey")
        m_framework.loadFont("DejaVuSerif")
        m_framework.loadFont("DejaVuSans-Bold")
        m_framework.loadFont("DejaVuSerif-Italic")
        m_framework.setViewLimitsToMinScale(1000, maxScale: 0, panArea: nil)

        // 3. Create and assign the View Controller
        m_view_controller = ViewController(aFrameWork: m_framework, aBounds: bounds)
        self.window?.rootViewController = m_view_controller
        self.window?.backgroundColor = UIColor.white
        self.window?.makeKeyAndVisible()
        
        loadSettings()
            
        // 4. Set up and present the SwiftUI Chat Overlay
        let chatViewModel = ChatViewModel()
        self.m_chat_view_model = chatViewModel
                    
        // Define what happens when the user taps "Send" in the UI.
        chatViewModel.onSendPrompt =
            {
            [weak self] prompt in
            guard let self = self else { return }
            let _ = self.m_framework.askFieldAssistantAsync(self, prompt: prompt)
            }
            
        chatViewModel.onClose =
            {
            [weak self] in
            self?.m_view_controller?.dismiss(animated: true, completion: nil)
            }
                                
        m_view_controller.onOpenAssistant =
            {
            [weak self] in
            self?.toggleChatSheet()
            }
                    
        }

    func ctAiTaskDidFinish(withResult aResult: CtResult, taskType aTaskType: CtAITaskType, data aData: String!)
        {
            if (aTaskType == CtAITaskType.loadModel)
            {
                print("Model loaded: \(aResult)")
            }
            else if (aTaskType == CtAITaskType.openFieldAssistant)
            {
                print("Field assistant opened: \(aResult)")
            }
            else if (aTaskType == CtAITaskType.chat)
            {
                print("Chat asked: \(aResult)")
                let answer = aData
                print("Answer: \(answer)")
            }
        }
    
    func ctAskFieldAssistantDidFinish(withResult aResult: CtResult, fieldAssistantResult aFieldAssistantResult: CtFieldAssistantResult!)
        {
        print("Field assistant replied: \(aFieldAssistantResult.answer ?? "")")
        // Pass the AI's response to the SwiftUI list
        if let answer = aFieldAssistantResult.answer
            {
            m_chat_view_model?.receiveResponse(answer)
            }

        // Show the first referenced asset if any.
        if let first_asset = aFieldAssistantResult.assetArray.first
            {
            let result = m_framework.insertPushPin(first_asset.locationDegrees,
                                                   coordType: CtCoordType.degree,
                                                   stringAttrib: first_asset.name,
                                                   color: "ncsgreen",
                                                   iconChar: 0,
                                                   id: m_asset_pushpin_id)
            m_asset_pushpin_id = result.objectId
            
            let a = m_framework.animateTransitions
            m_framework.animateTransitions = true
            m_framework.scaleDenominatorInView = 25000
            m_framework.rotation = 0.0
            m_framework.setViewCenter(first_asset.locationDegrees, coordType: CtCoordType.degree)
            m_framework.animateTransitions = a
            }
        }
    
    func sceneDidBecomeActive(_ scene: UIScene)
        {
        // This is the SAFE place to trigger GPU / Metal tasks!
        if !m_ai_loaded && m_framework != nil
            {
            let urls = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask)
            let ai_model = "gemma-4-E2B-it-Q4_K_M.gguf"
            let ai_url = urls[0].appendingPathComponent(ai_model)
            let db_url = urls[0].appendingPathComponent("yosemite.ctai")
            let embedding_model_url = urls[0].appendingPathComponent("model.onnx")
            let vocab_url = urls[0].appendingPathComponent("vocab.txt")
            
            print("App is active: Loading AI models via Metal...")
            
            var e = m_framework.loadAIModelAsync(self, fileName:ai_url.path)
            e = m_framework.openFieldAssistantAsync(self, databasePath: db_url.path, databaseKey: "", embeddingModelPath: embedding_model_url.path, vocabPath: vocab_url.path)
            
            m_ai_loaded = true
            }
        }
    
    func sceneDidEnterBackground(_ scene: UIScene)
        {
        saveSettings()
        }

    func sceneWillEnterForeground(_ scene: UIScene)
        {
        loadSettings()
        }
        
    func loadSettings()
        {
        let defaults = UserDefaults.standard
        if let view_state_string = defaults.string(forKey: "viewState")
            {
            let view_state = CartoTypeViewState()
            view_state.read(fromXml: view_state_string)
            
            let current_view_state = m_framework.viewState!
            view_state.widthInPixels = current_view_state.widthInPixels
            view_state.heightInPixels = current_view_state.heightInPixels
            
            m_framework.viewState = view_state
            }
        
        if let route_string = defaults.string(forKey: "route"), !route_string.isEmpty
            {
            m_framework.readRoute(fromXml: route_string)
            m_view_controller.updateRouteStatus()
            }
        
        if let saved_map_objects = defaults.data(forKey: "savedMapObjects")
            {
            m_framework.readMap(0, data: saved_map_objects)
            }
        }
    
    func saveSettings()
        {
        let view_state = m_framework.viewState
        let view_state_string = view_state?.toXml()
        let defaults = UserDefaults.standard
        defaults.set(view_state_string, forKey: "viewState")
        
        var route_string = ""
        if m_framework.route != nil
            {
            route_string = m_framework.writeRoute(asXmlString: m_framework.route, fileType: CtFileType.ctroute)
            }
        defaults.set(route_string, forKey: "route")
        
        let find_param = CartoTypeFindParam()!
        find_param.layers = "pushpin"
        let saved_map_objects = m_framework.saveMap(0, param: find_param)!
        if saved_map_objects.endIndex > 1
            {
            defaults.set(saved_map_objects, forKey: "savedMapObjects")
            }
        }
    
    func toggleChatSheet()
        {
        guard let root_vc = m_view_controller, let chat_view_model = m_chat_view_model else { return }
        if root_vc.presentedViewController != nil
            {
            root_vc.dismiss(animated: true, completion: nil)
            }
        else
            {
            // Create a FRESH View Controller bound to your EXISTING chat history
            let chat_vc = UIHostingController(rootView: ChatView(viewModel: chat_view_model))

            if #available(iOS 15.0, *)
                {
                if let sheet = chat_vc.sheetPresentationController
                    {
                    // Because this is a fresh sheet, it will default to the first detent (.medium())
                    sheet.detents = [.medium(), .large()]
                    sheet.largestUndimmedDetentIdentifier = .medium
                    sheet.prefersGrabberVisible = true
                    sheet.prefersScrollingExpandsWhenScrolledToEdge = false
                    }
                }
            root_vc.present(chat_vc, animated: true, completion: nil)
            }
        }

    }
