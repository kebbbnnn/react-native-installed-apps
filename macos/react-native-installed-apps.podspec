require "json"

package = JSON.parse(File.read(File.join(__dir__, "..", "package.json")))

Pod::Spec.new do |s|
  s.name         = "react-native-installed-apps"
  s.version      = package["version"]
  s.summary      = package["description"]
  s.homepage     = package["homepage"]
  s.license      = package["license"]
  s.authors      = package["author"]

  s.platforms    = { :osx => "10.14" }
  s.source       = { :git => "https://github.com/AIgrator/app-scanner.git", :tag => "#{s.version}" }

  s.source_files = "*.{h,m,mm,swift}"

  s.dependency "React-Core"

  # Use install_modules_dependencies helper to install the dependencies if React Native >= 0.71.0
  if respond_to?(:install_modules_dependencies, true)
    install_modules_dependencies(s)
  else
    s.dependency "ReactCommon/turbomodule/core"
  end
end
